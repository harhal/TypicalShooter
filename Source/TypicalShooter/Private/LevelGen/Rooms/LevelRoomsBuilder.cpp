#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "Components/CapsuleComponent.h"
#include "EngineUtils.h"
#include "GameLoop/RunSession.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "ItemsContainer.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/LevelGeometry.h"
#include "LevelGen/LevelTheme.h"
#include "LevelGen/LevelSeeds.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelBonusElevator.h"
#include "LevelGen/Rooms/LevelCover.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Rooms/LevelCorridorStyle.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelElevatorCab.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/LevelPieceSpawner.h"
#include "LevelGen/Rooms/LevelElevatorStyle.h"
#include "LevelGen/Rooms/LevelRewardRarity.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelRoomPiecePrefabs.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "LevelGen/States/TileStateNeeds.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTiles.h"
#include "LevelGen/Tiles/LevelTilePrefabActor.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleTrigger.h"
#include "Net/UnrealNetwork.h"
#include "LevelGen/Rooms/LevelShopOffer.h"
#include "TimerManager.h"
#include "TypicalShooter.h"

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
	DOREPLIFETIME(ALevelRoomsBuilder, RewardLinks);
}

void ALevelRoomsBuilder::BeginPlay()
{
	Super::BeginPlay();
	if (bGenerateOnBeginPlay && HasAuthority())
	{
		RunSeed = GetStartRunSeed();
		LevelNumber = 0;
		StartRun();
		if (URunSession* Session = Run ? URunSession::Get(this) : nullptr)
		{
			Session->BeginRun();
		}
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
	if (Biome)
	{
		// What the biome's styles say about the plan (BiomeSettings R10a, R14) travels to clients in BuildInfo.Rooms.
		Rooms.BigArenaHeights = LevelRoomStyles::GetHeightOptions(Biome->Rooms.BigArenaStyles);
		if (const ULevelCorridorStyle* Corridors = Biome->Rooms.CorridorStyle)
		{
			Rooms.CorridorStraightChance = Corridors->StraightChance;
		}
	}
	if (!Biome || !LevelRooms::Generate(Rooms, UsedSeed, GetDefault<ULevelGenSettings>()->MaxAttempts, Generated))
	{
		return false;
	}
	// Through an exit the new level stands around the exit's cab, its entrance door's floor at the cab's platform; the
	// cab rides on (simulated) while the level appears around it (A4a, A4b).
	FVector Origin = FVector::ZeroVector;
	if (IsValid(CarriedCab))
	{
		Origin = CarriedCab->GetActorLocation() - FLevelRoomGeometry::FromSettings().GetCellLocation(Generated.GetElevatorCell(Generated.Entrance));
		ElevatorCabs.Remove(CarriedCab);
	}
	RewardLinks.Reset();
	// The exits' destinations from the new layout, before its pieces: their lifts' style (RunBiomes R8).
	Layout = Generated;
	ExitBiomes = MakeExitBiomes();
	BuildPieces(Generated, Origin);
	BuildInfo.Origin = Origin;
	BuildInfo.BuildNumber = AppliedBuildNumber = BuildInfo.BuildNumber + 1;
	BuildInfo.Seed = Generated.Seed;
	BuildInfo.Biome = Biome;
	BuildInfo.Rooms = Rooms;
	BuildInfo.ExitBiomes = ExitBiomes;
	FillRunBuildInfo();
	ForceNetUpdate();
	SetUpDoors();
	SetUpElevatorCabs();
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
	// The pieces depend on the params beside the layout (room cores, LevelGenerationRules B2).
	Rooms = Info.Rooms;
	ExitBiomes = Info.ExitBiomes;
	BuildPieces(Generated, Info.Origin);
	ShowRewardLinks();
}

void ALevelRoomsBuilder::BuildPieces(const FLevelRoomLayout& Built, const FVector& Origin)
{
	Clear();
	Layout = Built;
	Occupancy = LevelCellOccupancy::ClaimStructure(Layout);
	Geometry = FLevelRoomGeometry::FromSettings();
	Geometry.Origin = Origin;
	PickRoomStyles();
	PlaceDoorMechanisms();
	PlaceCores();
	PlaceStructures();
	const TArray<FLevelRoomPiece> AllPieces = LevelRoomPieces::Collect(Layout);
	FLevelPieceSpawner Spawner(*GetWorld(), Geometry);
	Spawner.LevelNumber = LevelNumber;
	Spawner.Owner = this;
	Spawner.Tag = ULevelGenSettings::Get().PieceTag;
	Spawner.Theme = Biome->Theme;
	Spawner.GetStyle = [this](const FLevelRoomPiece& Piece) { return GetPieceStyle(Piece); };
	Spawner.SpawnAll(AllPieces, Layout.Seed);
	Pieces.Append(Spawner.GetSpawned());
	SpawnCores();
	SpawnStructures();
	// One tile per cell, from the needed to the filling (TileOccupancy R2): rewards before spawns, cover last.
	SpawnRewardTiles();
	SpawnPointTiles();
	// The last tiles, on the cells left (TileOccupancy R3); the same on every machine.
	LevelRooms::PlaceCover(Layout, Rooms.Cover, Occupancy);
	ApplyLights();
	ApplySky();
	PlanPuzzleSlots(AllPieces, Spawner);
	DropPuzzlesWithoutTriggers();
	PlacePuzzleMechanisms();
	// Rarity along the way once the puzzles are fitted (LevelGenerationRules B10); the same on every machine.
	ReadEfforts();
	LevelRewardRarity::Apply(Layout, Rooms);
}

AActor* ALevelRoomsBuilder::SpawnPiece(const TSoftClassPtr<AActor>& Prefab, const FTransform& Transform)
{
	if (!GetWorld() || !Biome)
	{
		return nullptr;
	}
	FLevelPieceSpawner Spawner(*GetWorld(), Geometry);
	Spawner.Owner = this;
	Spawner.Tag = ULevelGenSettings::Get().PieceTag;
	AActor* Actor = Spawner.Spawn(Prefab, Transform);
	if (Actor)
	{
		Pieces.Add(Actor);
	}
	return Actor;
}

void ALevelRoomsBuilder::SetUpDoors()
{
	for (int32 Index = 0; Index < Layout.Doors.Num(); ++Index)
	{
		const FLevelDoor& Door = Layout.Doors[Index];
		ALevelDoor* Actor = nullptr;
		// Stairs are an open ramp: no door actor.
		UClass* Class = LevelCells::IsVertical(Door.Dir) ? nullptr : PickDoor(Index);
		if (Class)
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
	FRandomStream Random = LevelSeeds::MakeStream(Layout.Seed, ELevelSeedStream::LevelRoomExits);
	for (int32 Index = Options.Num() - 1; Index > 0; --Index)
	{
		Options.Swap(Index, Random.RandRange(0, Index));
	}
	return Options;
}

void ALevelRoomsBuilder::SetUpExits()
{
	if (Rooms.bFinale)
	{
		SetUpFinale();
		return;
	}
	const TArray<FLevelParams> Options = GetExitOptions();
	SpawnExit(Layout.MainExit, GetExitOption(Options, 0));
	FRandomStream Random = LevelSeeds::MakeStream(Layout.Seed, ELevelSeedStream::LevelRoomBonusElevators);
	for (int32 Index = 0; Index < Layout.BonusElevators.Num(); ++Index)
	{
		const FLevelBonusElevator& Spot = Layout.BonusElevators[Index];
		ALevelExit* Exit = SpawnExit(Spot.Block, GetExitOption(Options, Index + 1));
		if (Exit)
		{
			Exit->GetStates()->SetNeedsPower(true); // its boss's (TileStates R18)
			BreakIfLeadsNowhere(*Exit);
		}
		SetUpBonusElevator(Spot, Exit, Random);
	}
}

ALevelExit* ALevelRoomsBuilder::SpawnExit(const int32 Elevator, const FLevelParams& Params)
{
	if (!Layout.Blocks.IsValidIndex(Elevator) || Layout.Blocks[Elevator].Cells.IsEmpty())
	{
		return nullptr;
	}
	// On the face opposite the elevator's door, facing out, a bit inside.
	const FLevelCell Cell = Layout.GetElevatorCell(Elevator);
	const TArray<int32> ElevatorDoors = Layout.GetDoorsOf(Elevator);
	ELevelCellDir Face = ELevelCellDir::Right;
	if (!ElevatorDoors.IsEmpty())
	{
		const FLevelDoor& Door = Layout.Doors[ElevatorDoors[0]];
		Face = LevelCells::Opposite(Door.Cell == Cell ? Door.Dir : LevelCells::Opposite(Door.Dir));
	}
	FTransform Transform = Geometry.GetFaceTransform(Cell, Face);
	Transform.AddToTranslation(-Transform.GetRotation().GetForwardVector() * ULevelGenSettings::Get().ExitInset);
	const ULevelBiome* ExitBiome = Params.Biome ? Params.Biome.Get() : Biome.Get();
	const ULevelRoomStyle* ExitStyle = ExitBiome ? ExitBiome->Rooms.ElevatorStyle.Get() : nullptr;
	UClass* ExitClass = PickActorTile(ELevelTileRole::Exit, ExitStyle, Elevator, TileStateNeeds::ForExit(Elevator != Layout.MainExit));
	if (!ExitClass)
	{
		Exits.Add(nullptr); // the exits' order is the cabs' one
		return nullptr;
	}
	ALevelExit* Exit = GetWorld()->SpawnActorDeferred<ALevelExit>(ExitClass, Transform, this);
	Exit->SetNextParams(Params);
	Exit->FinishSpawning(Transform);
	FLevelTilePrefabContext TileContext;
	TileContext.Role = ELevelTileRole::Exit;
	TileContext.LevelNumber = LevelNumber;
	TileContext.Seed = HashCombine(::GetTypeHash(Layout.Seed), GetTypeHash(Cell));
	TileContext.Cell = FIntVector(FMath::RoundToInt(Cell.Hex.GetQ()), FMath::RoundToInt(Cell.Hex.GetR()), Cell.Layer);
	if (ExitBiome && ExitBiome->Theme)
	{
		TileContext.ThemeMaterial = ExitBiome->Theme->ThemeMaterial;
		TileContext.ThemeColors = ExitBiome->Theme->Colors;
	}
	if (ExitStyle)
	{
		if (const FLevelMaterialOverride* Override = ExitStyle->FindMaterialOverride(ELevelTileRole::Exit))
		{
			TileContext.MaterialOverride = Override->Material;
		}
	}
	Exit->SetTileContext(TileContext);
	Exit->GetUsedDelegate().AddUObject(this, &ALevelRoomsBuilder::OnExitUsed);
	Exits.Add(Exit);
	SealExitInFights(*Exit, Elevator);
	return Exit;
}

void ALevelRoomsBuilder::SealExitInFights(ALevelExit& Exit, const int32 Shaft) const
{
	for (const int32 Door : Layout.GetDoorsOf(Shaft))
	{
		if (ALevelArena* Arena = FindArena(Layout.Doors[Door].GetOtherBlock(Shaft)))
		{
			Arena->Objects.AddUnique(Exit.GetStates());
		}
	}
}

void ALevelRoomsBuilder::OnExitUsed(const ALevelExit* Exit)
{
	const int32 ExitIndex = Exits.IndexOfByKey(Exit);
	if (ExitIndex == INDEX_NONE || PendingExit != INDEX_NONE)
	{
		return;
	}
	PendingExit = ExitIndex;
	TryDepartPendingExit();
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
		VisitedBiomes.AddUnique(Biome);
	}
	Rooms = Next.Rooms;
	if (Run)
	{
		DifficultyLevel = Next.Level;
	}
	++LevelNumber;
	UE_LOG(LogTypicalShooter, Log, TEXT("Room level %d through exit %d"), LevelNumber, ExitIndex);
	// Seamless (LevelGenerationRules A4, A4a): the exit's cab carries on as the entrance cab, its door on the same face.
	CarriedCab = ElevatorCabs.IsValidIndex(ExitIndex + 1) ? ElevatorCabs[ExitIndex + 1].Get() : nullptr;
	Rooms.EntranceFace = IsValid(CarriedCab) ? CarriedCab->DoorFace : INDEX_NONE;
	GenerateAndBuild(LevelSeeds::MakeLevelSeed(RunSeed, LevelNumber, ExitIndex));
	CarriedCab = nullptr;
}

FVector ALevelRoomsBuilder::GetEntranceLocation() const
{
	if (!ElevatorCabs.IsEmpty() && IsValid(ElevatorCabs[0]))
	{
		// On the entrance cab's platform, wherever its ride starts (LevelGenerationRules A3).
		return ElevatorCabs[0]->GetActorLocation();
	}
	return Layout.Blocks.IsValidIndex(Layout.Entrance) && !Layout.Blocks[Layout.Entrance].Cells.IsEmpty()
		? Geometry.GetCellLocation(Layout.GetElevatorCell(Layout.Entrance))
		: GetActorLocation();
}

void ALevelRoomsBuilder::MovePlayersToEntrance() const
{
	const FVector Entrance = GetEntranceLocation();
	const FLevelCell EntranceCell = Layout.GetElevatorCell(Layout.Entrance);
	const int32 DoorFace = !ElevatorCabs.IsEmpty() && IsValid(ElevatorCabs[0]) ? ElevatorCabs[0]->DoorFace : INDEX_NONE;
	// Players start facing the door (LevelGenerationRules A4).
	const FRotator Facing(0.f, DoorFace == INDEX_NONE ? 0.f : HexFaces::StepDegrees * DoorFace, 0.f);
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		It->GetRootComponent()->SetMobility(EComponentMobility::Movable); // static in the map: play refuses to move it
		It->SetActorLocationAndRotation(Entrance + FVector(0.f, 0.f, It->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()), Facing, false, nullptr, ETeleportType::TeleportPhysics);
	}
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APawn* Pawn = It->IsValid() ? (*It)->GetPawn() : nullptr;
		// Riding the carried cab: the level changed around them, they stay as they are (A4a).
		if (!Pawn || (IsValid(CarriedCab) && Geometry.FindCell(Pawn->GetActorLocation()).Hex == EntranceCell.Hex))
		{
			continue;
		}
		Pawn->TeleportTo(Entrance + FVector(0.f, 0.f, Pawn->GetDefaultHalfHeight()), Facing, false, true);
		(*It)->SetControlRotation(Facing);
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
	DestroyAll(ElevatorCabs);
	DestroyAll(Covers);
	DestroyAll(ShopOffers);
	DestroyAll(Exits);
	DestroyAll(Mechanisms);
	DestroyAll(Arenas);
	DestroyAll(BlockArenas);
	DestroyAll(BonusElevators);
	DestroyAll(Puzzles);
	DestroyAll(PuzzleTriggers);
	RoomStyles.Reset();
	Cores.Reset();
	CorePlacements.Reset();
	Structures.Reset();
	StructurePlacements.Reset();
	Occupancy = FLevelCellOccupancy();
	SpawnTileCells.Reset();
	RewardTileCells.Reset();
	CoreRewardPoints.Reset();
	TileRewardPoints.Reset();
	SpawnPoints.Reset();
	ReportedMissingTiles.Reset();
	ReportedMissingObjects.Reset();
}

UClass* ALevelRoomsBuilder::PickActorTile(const ELevelTileRole TileRole, const ULevelRoomStyle* Style, const int32 Index, const int32 States)
{
	FLevelTileQuery Query;
	Query.Role = TileRole;
	Query.States = States;
	// Far from the static pieces' indices, a range per role.
	const int32 TileSeed = LevelTiles::MakePieceSeed(Layout.Seed, ULevelGenSettings::Get().ActorTileSeedRange * (1 + static_cast<int32>(TileRole)) + Index);
	UClass* Class = LevelRoomPiecePrefabs::PickActorClass(Style, Query, TileSeed);
	if (!Class)
	{
		ReportMissingTile(TileRole, Style, States);
	}
	return Class;
}

UClass* ALevelRoomsBuilder::PickDoor(const int32 Index)
{
	const FLevelDoor& Door = Layout.Doors[Index];
	// A puzzle's follow-up fight in a corridor locks its doors but the reward rooms' walls.
	const bool bFight = Door.State != ELevelDoorState::RewardRoomWall && Layout.Puzzles.ContainsByPredicate([this, &Door](const FLevelArenaPuzzle& Puzzle)
	{
		return Door.Joins(Puzzle.Block) && !Layout.Blocks[Puzzle.Block].IsArena();
	});
	return PickActorTile(ELevelTileRole::Door, GetDoorStyle(Door), Index, TileStateNeeds::ForDoor(Door.bHeldOpen ? ELevelDoorState::Mechanism : Door.State, bFight));
}

UClass* ALevelRoomsBuilder::PickSlotObject(const ELevelSlotKind Kind, const ULevelRoomStyle* Style, const int32 Index)
{
	const ULevelTileSet* Set = Style ? Style->TileSet.Get() : nullptr;
	const int32 ObjectSeed = LevelSeeds::Salt(LevelTiles::MakePieceSeed(Layout.Seed, ULevelGenSettings::Get().SlotObjectSeedRange * static_cast<int32>(Kind) + Index), ELevelSeedStream::LevelRoomSlotObjects);
	const ULevelSlotObject* Object = Set ? LevelSlotObjects::Pick(*Set, Kind, ObjectSeed, TileStateNeeds::ForSlotObject(Kind)) : nullptr;
	UClass* Class = Object ? Object->Prefab.LoadSynchronous() : nullptr;
	if (Class && Class->IsChildOf(LevelSlotObjects::GetPrefabClass(Kind)))
	{
		return Class;
	}
	if (!ReportedMissingObjects.Contains(Kind))
	{
		ReportedMissingObjects.Add(Kind);
		UE_LOG(LogTypicalShooter, Warning, TEXT("Room level: no usable %s slot object in the set of %s, such slots stay empty"),
			*LevelSlotObjects::GetKindName(Kind), Style ? *Style->GetName() : TEXT("(no style)"));
	}
	return nullptr;
}

void ALevelRoomsBuilder::ReportMissingTile(const ELevelTileRole TileRole, const ULevelRoomStyle* Style, const int32 States)
{
	if (ReportedMissingTiles.Contains(TileRole))
	{
		return;
	}
	ReportedMissingTiles.Add(TileRole);
	UE_LOG(LogTypicalShooter, Warning, TEXT("Room level: no usable %s tile in the set of %s%s, such pieces are left out"),
		*StaticEnum<ELevelTileRole>()->GetNameStringByValue(static_cast<int64>(TileRole)), Style ? *Style->GetName() : TEXT("(no style)"),
		States ? *FString::Printf(TEXT(" supporting %s"), *TileStateNeeds::Describe(States)) : TEXT(""));
}
