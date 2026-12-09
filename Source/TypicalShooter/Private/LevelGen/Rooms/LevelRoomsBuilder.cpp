#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "TypicalShooter.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelBuilder.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/LevelGeometry.h"
#include "ItemsContainer.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelBonusElevator.h"
#include "LevelGen/Rooms/LevelCover.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelLift.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelCorridorDecor.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleTrigger.h"
#include "Shop/LevelShopOffer.h"
#include "LevelGen/Rooms/LevelRailing.h"
#include "LevelGen/Rooms/LevelGrate.h"

const FName ALevelRoomsBuilder::PieceTag(TEXT("LevelRoomPiece"));

ALevelRoomsBuilder::ALevelRoomsBuilder()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	bAlwaysRelevant = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ALevelRoomsBuilder::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALevelRoomsBuilder, BuildInfo);
}

void ALevelRoomsBuilder::BeginPlay()
{
	Super::BeginPlay();
	if (bGenerateOnBeginPlay && HasAuthority())
	{
		RunSeed = Seed != 0 ? Seed : FMath::Max(1, FMath::Rand());
		LevelNumber = 0;
		StartRun();
		GenerateAndBuild(RunSeed);
	}
}

void ALevelRoomsBuilder::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Clear();
	Super::EndPlay(EndPlayReason);
}

bool ALevelRoomsBuilder::GenerateAndBuild(const int32 InSeed)
{
	const int32 UsedSeed = InSeed != 0 ? InSeed : FMath::Max(1, FMath::Rand());
	FLevelRoomLayout Generated;
	if (!Biome || !LevelRooms::Generate(Rooms, UsedSeed, GetDefault<ULevelGenSettings>()->MaxAttempts, Generated))
	{
		return false;
	}
	BuildPieces(Generated);
	BuildInfo.BuildNumber = AppliedBuildNumber = BuildInfo.BuildNumber + 1;
	BuildInfo.Seed = Generated.Seed;
	BuildInfo.Biome = Biome;
	BuildInfo.Rooms = Rooms;
	FillRunBuildInfo();
	ForceNetUpdate();
	SetUpDoors();
	SetUpLifts();
	SetUpCover();
	SetUpShop();
	SetUpMechanisms();
	SetUpArenas();
	SetUpExits();
	SetUpPuzzles();
	MovePlayersToEntrance();
	UE_LOG(LogTypicalShooter, Log, TEXT("Room level built: seed %d, %d blocks, %d doors, %d pieces"), Layout.Seed, Layout.Blocks.Num(),
		Layout.Doors.Num(), Pieces.Num());
	return true;
}

void ALevelRoomsBuilder::OnRep_BuildInfo()
{
	ApplyBuildInfo(BuildInfo);
}

void ALevelRoomsBuilder::ApplyBuildInfo(const FLevelBuildInfo& Info)
{
	if (Info.BuildNumber == 0 || Info.BuildNumber == AppliedBuildNumber || !Info.Biome)
	{
		return;
	}
	FLevelRoomLayout Generated;
	if (!LevelRooms::Generate(Info.Rooms, Info.Seed, 1, Generated))
	{
		UE_LOG(LogTypicalShooter, Error, TEXT("Room level build %d: seed %d does not generate here"), Info.BuildNumber, Info.Seed);
		return;
	}
	AppliedBuildNumber = Info.BuildNumber;
	Biome = Info.Biome;
	BuildPieces(Generated);
}

void ALevelRoomsBuilder::BuildPieces(const FLevelRoomLayout& Built)
{
	Clear();
	Layout = Built;
	Geometry = FLevelRoomGeometry::FromSettings();
	const FLevelRoomsBiome& Set = Biome->Rooms;
	PickArenaStyles();
	const TArray<FLevelRoomPiece> AllPieces = LevelRoomPieces::Collect(Layout);
	const TSoftClassPtr<AActor> DefaultRailing = Set.Railing.IsNull() ? TSoftClassPtr<AActor>(ALevelRailing::StaticClass()) : Set.Railing;
	const TSoftClassPtr<AActor> DefaultGrate = Set.Grate.IsNull() ? TSoftClassPtr<AActor>(ALevelGrate::StaticClass()) : Set.Grate;
	const TMap<int32, FLevelCorridorDecorSlot> Niches = PickCorridorDecor(AllPieces);
	for (int32 Index = 0; Index < AllPieces.Num(); ++Index)
	{
		const FLevelRoomPiece& Piece = AllPieces[Index];
		if (const FLevelCorridorDecorSlot* Niche = Niches.Find(Index))
		{
			SpawnChamferWithNiche(Piece, *Niche);
			continue;
		}
		const TSoftClassPtr<AActor>* Prefab = nullptr;
		switch (Piece.Kind)
		{
		case ELevelRoomPieceKind::Floor: Prefab = &Set.GetFloor(Piece.RoomKind); break;
		case ELevelRoomPieceKind::Ramp: Prefab = &Set.Ramp; break;
		case ELevelRoomPieceKind::Wall: Prefab = &Set.Wall; break;
		case ELevelRoomPieceKind::Doorway: Prefab = &Set.Doorway; break;
		case ELevelRoomPieceKind::Stripe: Prefab = Piece.Door == INDEX_NONE ? &Set.Stripe : &Set.DoorStripe; break;
		case ELevelRoomPieceKind::Chamfer: Prefab = &Set.Chamfer; break;
		case ELevelRoomPieceKind::Railing: Prefab = &DefaultRailing; break;
		case ELevelRoomPieceKind::Grate: Prefab = &DefaultGrate; break;
		}
		if (AActor* Actor = SpawnPiece(*Prefab, GetPieceTransform(Piece)))
		{
			ApplyTheme(*Actor, Piece.Kind, GetPieceTheme(Piece));
		}
	}
	ApplyLights();
	SpawnArenaDecor(AllPieces);
}

FTransform ALevelRoomsBuilder::GetPieceTransform(const FLevelRoomPiece& Piece) const
{
	switch (Piece.Kind)
	{
	case ELevelRoomPieceKind::Floor:
	case ELevelRoomPieceKind::Grate:
		return FTransform(Geometry.GetCellLocation(Piece.Cell));
	case ELevelRoomPieceKind::Chamfer:
		return Geometry.GetChamferTransform(Piece.Cell, Piece.Chamfer, Piece.Layers);
	case ELevelRoomPieceKind::Ramp:
	case ELevelRoomPieceKind::Stripe:
		return FTransform(FRotator(0.f, FLevelGeometry::GetFaceYaw(LevelCells::ToFace(Piece.Dir)), 0.f), Geometry.GetCellLocation(Piece.Cell));
	default:
		return Geometry.GetFaceTransform(Piece.Cell, Piece.Dir);
	}
}

AActor* ALevelRoomsBuilder::SpawnPiece(const TSoftClassPtr<AActor>& Prefab, const FTransform& Transform)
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
		Actor->Tags.Add(PieceTag);
		Pieces.Add(Actor);
	}
	return Actor;
}

void ALevelRoomsBuilder::SetUpDoors()
{
	UClass* Class = Biome->Rooms.DoorClass.LoadSynchronous();
	Class = Class ? Class : ALevelDoor::StaticClass();
	for (const FLevelDoor& Door : Layout.Doors)
	{
		ALevelDoor* Actor = nullptr;
		// Stairs are an open ramp: no door actor.
		if (!LevelCells::IsVertical(Door.Dir))
		{
			const FTransform Transform = Geometry.GetFaceTransform(Door.Cell, Door.Dir);
			Actor = GetWorld()->SpawnActorDeferred<ALevelDoor>(Class, Transform, this);
			Actor->SetState(Door.State);
			Actor->FinishSpawning(Transform);
		}
		Doors.Add(Actor);
	}
}

TArray<FLevelParams> ALevelRoomsBuilder::GetShuffledOptions() const
{
	TArray<FLevelParams> Options = NextLevelOptions;
	if (Options.IsEmpty())
	{
		FLevelParams Same;
		Same.Biome = Biome;
		Same.Rooms = Rooms;
		Options.Add(Same);
	}
	FRandomStream Random(HashCombine(GetTypeHash(Layout.Seed), GetTypeHash(FStringView(TEXT("LevelRoomExits")))));
	for (int32 Index = Options.Num() - 1; Index > 0; --Index)
	{
		Options.Swap(Index, Random.RandRange(0, Index));
	}
	return Options;
}

void ALevelRoomsBuilder::SetUpExits()
{
	const TArray<FLevelParams> Options = GetExitOptions();
	if (ALevelExit* Main = SpawnExit(Layout.MainExit, Options[0]))
	{
		Main->Open();
	}
	FRandomStream Random(HashCombine(GetTypeHash(Layout.Seed), GetTypeHash(FStringView(TEXT("LevelRoomBonusElevators")))));
	for (int32 Index = 0; Index < Layout.BonusElevators.Num(); ++Index)
	{
		const FLevelBonusElevator& Spot = Layout.BonusElevators[Index];
		SetUpBonusElevator(Spot, SpawnExit(Spot.Block, Options[(Index + 1) % Options.Num()]), Random);
	}
}

ALevelExit* ALevelRoomsBuilder::SpawnExit(const int32 Elevator, const FLevelParams& Params)
{
	if (!Layout.Blocks.IsValidIndex(Elevator) || Layout.Blocks[Elevator].Cells.IsEmpty())
	{
		return nullptr;
	}
	// On the face opposite the elevator's door, facing out, a bit inside.
	const FLevelCell Cell = Layout.Blocks[Elevator].Cells[0];
	const TArray<int32> ElevatorDoors = Layout.GetDoorsOf(Elevator);
	ELevelCellDir Face = ELevelCellDir::Right;
	if (!ElevatorDoors.IsEmpty())
	{
		const FLevelDoor& Door = Layout.Doors[ElevatorDoors[0]];
		Face = LevelCells::Opposite(Door.Cell == Cell ? Door.Dir : LevelCells::Opposite(Door.Dir));
	}
	FTransform Transform = Geometry.GetFaceTransform(Cell, Face);
	Transform.AddToTranslation(-Transform.GetRotation().GetForwardVector() * ExitInset);
	ALevelExit* Exit = GetWorld()->SpawnActorDeferred<ALevelExit>(ALevelExit::StaticClass(), Transform, this);
	Exit->SetNextParams(Params);
	Exit->FinishSpawning(Transform);
	Exit->GetUsedDelegate().AddUObject(this, &ALevelRoomsBuilder::OnExitUsed);
	Exits.Add(Exit);
	return Exit;
}

void ALevelRoomsBuilder::OnExitUsed(const ALevelExit* Exit)
{
	const int32 ExitIndex = Exits.IndexOfByKey(Exit);
	if (ExitIndex == INDEX_NONE || PendingExit != INDEX_NONE)
	{
		return;
	}
	PendingExit = ExitIndex;
	// Not inside the exit's own broadcast: the rebuild destroys the exit.
	GetWorldTimerManager().SetTimerForNextTick(this, &ALevelRoomsBuilder::TravelThroughPendingExit);
}

void ALevelRoomsBuilder::TravelThroughPendingExit()
{
	const int32 ExitIndex = PendingExit;
	PendingExit = INDEX_NONE;
	if (!Exits.IsValidIndex(ExitIndex) || !IsValid(Exits[ExitIndex]))
	{
		return;
	}
	const FLevelParams Next = Exits[ExitIndex]->GetNextParams();
	if (Next.bEndsRun)
	{
		CompleteRun();
		return;
	}
	if (Next.Biome)
	{
		Biome = Next.Biome;
	}
	Rooms = Next.Rooms;
	if (Run)
	{
		DifficultyLevel = Next.Level;
	}
	++LevelNumber;
	UE_LOG(LogTypicalShooter, Log, TEXT("Room level %d through exit %d"), LevelNumber, ExitIndex);
	GenerateAndBuild(ALevelBuilder::MakeLevelSeed(RunSeed, LevelNumber, ExitIndex));
}

FVector ALevelRoomsBuilder::GetEntranceLocation() const
{
	return Layout.Blocks.IsValidIndex(Layout.Entrance) && !Layout.Blocks[Layout.Entrance].Cells.IsEmpty()
		? Geometry.GetCellLocation(Layout.Blocks[Layout.Entrance].Cells[0])
		: GetActorLocation();
}

void ALevelRoomsBuilder::MovePlayersToEntrance() const
{
	const FVector Entrance = GetEntranceLocation();
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		It->SetActorLocation(Entrance + FVector(0.f, 0.f, It->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()), false, nullptr, ETeleportType::TeleportPhysics);
	}
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (APawn* Pawn = It->IsValid() ? (*It)->GetPawn() : nullptr)
		{
			Pawn->TeleportTo(Entrance + FVector(0.f, 0.f, Pawn->GetDefaultHalfHeight()), Pawn->GetActorRotation(), false, true);
		}
	}
}

void ALevelRoomsBuilder::Clear()
{
	auto DestroyAll = [](auto& Actors)
	{
		for (AActor* Actor : Actors)
		{
			if (IsValid(Actor))
			{
				Actor->Destroy();
			}
		}
		Actors.Reset();
	};
	DestroyAll(Pieces);
	DestroyAll(Doors);
	DestroyAll(Lifts);
	DestroyAll(Covers);
	DestroyAll(ShopOffers);
	DestroyAll(Exits);
	DestroyAll(Mechanisms);
	DestroyAll(KeyContainers);
	DestroyAll(Arenas);
	DestroyAll(BonusElevators);
	DestroyAll(Puzzles);
	DestroyAll(PuzzleTriggers);
	ArenaStyles.Reset();
}
