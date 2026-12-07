#include "LevelGen/LevelBuilder.h"

#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "TypicalShooter.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "ItemsContainer.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/LevelEdgeSet.h"
#include "LevelGen/LevelGenerator.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/LevelGeometry.h"
#include "LevelGen/LevelLayout.h"
#include "LevelGen/LevelTileTemplate.h"

const FName ALevelBuilder::TileTag(TEXT("LevelTile"));
const FName ALevelBuilder::EdgeTag(TEXT("LevelEdge"));

ALevelBuilder::ALevelBuilder()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	bAlwaysRelevant = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ALevelBuilder::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALevelBuilder, BuildInfo);
}

void ALevelBuilder::OnRep_BuildInfo()
{
	ApplyBuildInfo(BuildInfo);
}

void ALevelBuilder::ApplyBuildInfo(const FLevelBuildInfo& Info)
{
	if (Info.BuildNumber == 0 || Info.BuildNumber == AppliedBuildNumber || !Info.Biome)
	{
		return;
	}
	FLevelLayout Generated;
	if (!LevelLayout::Generate(Info.Shape, Info.Biome->GetTemplates(), Info.Seed, 1, Generated))
	{
		UE_LOG(LogTypicalShooter, Error, TEXT("Level build %d: seed %d does not generate here (different assets?)"), Info.BuildNumber, Info.Seed);
		return;
	}
	AppliedBuildNumber = Info.BuildNumber;
	Build(Generated, Info.Biome->EdgeSet);
	UE_LOG(LogTypicalShooter, Log, TEXT("Level build %d applied: seed %d, %d tiles"), Info.BuildNumber, Info.Seed, Layout.Graph.GetTiles().Num());
}

void ALevelBuilder::BeginPlay()
{
	Super::BeginPlay();
	// Clients build from the replicated BuildInfo.
	if (bGenerateOnBeginPlay && HasAuthority())
	{
		RunSeed = Seed != 0 ? Seed : FMath::Max(1, FMath::Rand());
		LevelNumber = 0;
		GenerateAndBuild(RunSeed);
	}
}

bool ALevelBuilder::GenerateAndBuild(const int32 InSeed)
{
	const ULevelGenSettings* Settings = GetDefault<ULevelGenSettings>();
	const int32 UsedSeed = InSeed != 0 ? InSeed : FMath::Max(1, FMath::Rand());
	const TArray<const ULevelTileTemplate*> Templates = Biome ? Biome->GetTemplates() : TArray<const ULevelTileTemplate*>();
	FLevelLayout Generated;
	if (!LevelLayout::Generate(Shape, Templates, UsedSeed, Settings->MaxAttempts, Generated))
	{
		return false;
	}
	Build(Generated, Biome->EdgeSet);
	BuildInfo.BuildNumber = AppliedBuildNumber = BuildInfo.BuildNumber + 1;
	BuildInfo.Seed = Generated.Seed;
	BuildInfo.Biome = Biome;
	BuildInfo.Shape = Shape;
	ForceNetUpdate();
	SetUpWaves();
	SetUpContainers();
	SetUpExits();
	MovePlayersToEntrance();
	UE_LOG(LogTypicalShooter, Log, TEXT("Level built: seed %d, %d tiles, %d exits"), UsedSeed, Layout.Graph.GetTiles().Num(), Layout.Points.Exits.Num());
	return true;
}

int32 ALevelBuilder::MakeLevelSeed(const int32 InRunSeed, const int32 InLevelNumber, const int32 ExitIndex)
{
	const uint32 Hash = HashCombine(HashCombine(GetTypeHash(InRunSeed), GetTypeHash(InLevelNumber)), GetTypeHash(ExitIndex));
	const int32 Result = static_cast<int32>(Hash & 0x7fffffff);
	return Result != 0 ? Result : 1;
}

int32 ALevelBuilder::MakeContainerSeed(const int32 LevelSeed, const int32 Index)
{
	const uint32 Hash = HashCombine(HashCombine(GetTypeHash(LevelSeed), GetTypeHash(Index)), GetTypeHash(FStringView(TEXT("LevelContainer"))));
	const int32 Result = static_cast<int32>(Hash & 0x7fffffff);
	return Result != 0 ? Result : 1;
}

void ALevelBuilder::SetUpContainers()
{
	if (!HasAuthority() || !Biome)
	{
		return;
	}
	UClass* Class = Biome->ContainerClass.LoadSynchronous();
	if (!Class)
	{
		Class = AItemsContainer::StaticClass();
	}
	const ULevelGenSettings* Settings = GetDefault<ULevelGenSettings>();
	const FLevelGeometry Geometry{Settings->TileSize, Settings->HeightStep};
	for (int32 Index = 0; Index < Layout.ContainerTiles.Num(); ++Index)
	{
		const FHhAxialCoord& Tile = Layout.ContainerTiles[Index];
		const FTransform Transform(Geometry.GetTileLocation(Tile, Layout.Heights.FindRef(Tile)));
		AItemsContainer* Container = GetWorld()->SpawnActorDeferred<AItemsContainer>(Class, Transform, this);
		const bool bReward = Index < RewardContainerCount && RewardTable;
		Container->LootTable = bReward ? RewardTable.Get() : Biome->LootTable.Get();
		Container->LootLevel = FMath::Clamp(Biome->LootLevel, 1, 100);
		Container->LootSeed = MakeContainerSeed(Layout.Seed, Index);
		if (bReward)
		{
			Container->DisplayName = INVTEXT("Reward");
		}
		Container->FinishSpawning(Transform);
		Containers.Add(Container);
	}
}

void ALevelBuilder::OnExitUsed(const ALevelExit* Exit)
{
	const int32 ExitIndex = Exits.IndexOfByKey(Exit);
	if (ExitIndex == INDEX_NONE || PendingExit != INDEX_NONE)
	{
		return;
	}
	PendingExit = ExitIndex;
	// Not inside the exit's own broadcast: the rebuild destroys the exit.
	GetWorldTimerManager().SetTimerForNextTick(this, &ALevelBuilder::TravelThroughPendingExit);
}

void ALevelBuilder::TravelThroughPendingExit()
{
	const int32 ExitIndex = PendingExit;
	PendingExit = INDEX_NONE;
	if (!Exits.IsValidIndex(ExitIndex) || !IsValid(Exits[ExitIndex]))
	{
		return;
	}
	const FLevelParams Next = Exits[ExitIndex]->GetNextParams();
	if (Next.Biome)
	{
		Biome = Next.Biome;
	}
	Shape = Next.Shape;
	RewardTable = Next.RewardTable;
	++LevelNumber;
	UE_LOG(LogTypicalShooter, Log, TEXT("Level %d through exit %d"), LevelNumber, ExitIndex);
	GenerateAndBuild(MakeLevelSeed(RunSeed, LevelNumber, ExitIndex));
}

FVector ALevelBuilder::GetEntranceLocation() const
{
	const ULevelGenSettings* Settings = GetDefault<ULevelGenSettings>();
	const FLevelGeometry Geometry{Settings->TileSize, Settings->HeightStep};
	return Geometry.GetTileLocation(Layout.Points.Entrance, Layout.Heights.FindRef(Layout.Points.Entrance));
}

void ALevelBuilder::MovePlayersToEntrance() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const FVector Entrance = GetEntranceLocation();
	// Player starts for pawns that spawn later, pawns that already exist.
	for (TActorIterator<APlayerStart> It(World); It; ++It)
	{
		It->SetActorLocation(Entrance + FVector(0.f, 0.f, It->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()), false, nullptr, ETeleportType::TeleportPhysics);
	}
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		if (APawn* Pawn = It->IsValid() ? (*It)->GetPawn() : nullptr)
		{
			Pawn->TeleportTo(Entrance + FVector(0.f, 0.f, Pawn->GetDefaultHalfHeight()), Pawn->GetActorRotation(), false, true);
		}
	}
}

void ALevelBuilder::SetUpWaves()
{
	if (!HasAuthority() || !Biome)
	{
		return;
	}
	const ULevelGenSettings* Settings = GetDefault<ULevelGenSettings>();
	const FLevelGeometry Geometry{Settings->TileSize, Settings->HeightStep};
	const FTransform Transform(GetEntranceLocation());
	WaveSpawner = GetWorld()->SpawnActorDeferred<AEnemyWaveSpawner>(AEnemyWaveSpawner::StaticClass(), Transform, this);
	WaveSpawner->Waves = Biome->Waves;
	WaveSpawner->bLoopWaves = false;
	WaveSpawner->SpawnRadius = Settings->TileSize * SpawnSpreadShare;
	for (const FHhAxialCoord& Tile : Layout.SpawnTiles)
	{
		WaveSpawner->SpawnLocations.Add(Geometry.GetTileLocation(Tile, Layout.Heights.FindRef(Tile)));
	}
	WaveSpawner->FinishSpawning(Transform);
}

void ALevelBuilder::SetUpExits()
{
	if (!HasAuthority() || !Biome)
	{
		return;
	}
	TArray<FLevelParams> Options = NextLevelOptions;
	if (Options.IsEmpty())
	{
		FLevelParams Same;
		Same.Biome = Biome;
		Same.Shape = Shape;
		Options.Add(Same);
	}
	FRandomStream Random(HashCombine(GetTypeHash(Layout.Seed), GetTypeHash(FStringView(TEXT("LevelExits")))));
	for (int32 Index = Options.Num() - 1; Index > 0; --Index)
	{
		Options.Swap(Index, Random.RandRange(0, Index));
	}

	const ULevelGenSettings* Settings = GetDefault<ULevelGenSettings>();
	const FLevelGeometry Geometry{Settings->TileSize, Settings->HeightStep};
	for (int32 Index = 0; Index < Layout.Points.Exits.Num() && Index < Layout.Points.ExitFaces.Num(); ++Index)
	{
		const FLevelEdge* Gate = Layout.Edges.FindByPredicate([this, Index](const FLevelEdge& Edge)
		{
			return Edge.Kind == ELevelEdgeKind::ExitGate && Edge.Tile == Layout.Points.Exits[Index] && Edge.Face == Layout.Points.ExitFaces[Index];
		});
		if (!Gate)
		{
			continue;
		}
		const FTransform Transform = Geometry.GetEdgeTransform(*Gate);
		ALevelExit* Exit = GetWorld()->SpawnActorDeferred<ALevelExit>(ALevelExit::StaticClass(), Transform, this);
		Exit->SetNextParams(Options[Index % Options.Num()]);
		Exit->FinishSpawning(Transform);
		Exit->GetUsedDelegate().AddUObject(this, &ALevelBuilder::OnExitUsed);
		Exits.Add(Exit);
	}

	if (WaveSpawner && !WaveSpawner->IsCleared())
	{
		WaveSpawner->GetAllWavesClearedDelegate().AddUObject(this, &ALevelBuilder::OpenExits);
	}
	else
	{
		OpenExits();
	}
}

void ALevelBuilder::OpenExits()
{
	for (ALevelExit* Exit : Exits)
	{
		if (IsValid(Exit))
		{
			Exit->Open();
		}
	}
}

void ALevelBuilder::Build(const FLevelLayout& Built, const ULevelEdgeSet* EdgeSet)
{
	Clear();
	Layout = Built;
	const ULevelGenSettings* Settings = GetDefault<ULevelGenSettings>();
	const FLevelGeometry Geometry{Settings->TileSize, Settings->HeightStep};
	for (const FHhAxialCoord& Tile : Layout.Graph.GetTiles())
	{
		const FLevelTilePlacement* Placement = Layout.Placements.Find(Tile);
		if (Placement && Placement->Template)
		{
			const FTransform Transform = Geometry.GetTileTransform(Tile, Layout.Heights.FindRef(Tile), Placement->Rotation);
			SpawnPiece(Placement->Template->Prefab, Transform, TileTag);
		}
	}
	for (const FLevelEdge& Edge : Layout.Edges)
	{
		const FLevelEdgePiece* Piece = EdgeSet ? EdgeSet->FindPiece(Edge.Kind, FMath::Abs(Edge.FloorHere - Edge.FloorThere)) : nullptr;
		if (Piece)
		{
			SpawnPiece(Piece->Prefab, Geometry.GetEdgeTransform(Edge), EdgeTag);
		}
	}
}

void ALevelBuilder::Clear()
{
	for (AActor* Actor : BuiltActors)
	{
		if (IsValid(Actor))
		{
			Actor->Destroy();
		}
	}
	BuiltActors.Reset();
	if (IsValid(WaveSpawner))
	{
		WaveSpawner->Destroy();
	}
	WaveSpawner = nullptr;
	for (ALevelExit* Exit : Exits)
	{
		if (IsValid(Exit))
		{
			Exit->Destroy();
		}
	}
	Exits.Reset();
	for (AItemsContainer* Container : Containers)
	{
		if (IsValid(Container))
		{
			Container->Destroy();
		}
	}
	Containers.Reset();
}

void ALevelBuilder::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Clear();
	Super::EndPlay(EndPlayReason);
}

AActor* ALevelBuilder::SpawnPiece(const TSoftClassPtr<AActor>& Prefab, const FTransform& Transform, const FName Tag)
{
	UClass* Class = Prefab.LoadSynchronous();
	if (!Class || !GetWorld())
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* Actor = GetWorld()->SpawnActor<AActor>(Class, Transform, Params);
	if (Actor)
	{
		Actor->Tags.Add(Tag);
		BuiltActors.Add(Actor);
	}
	return Actor;
}
