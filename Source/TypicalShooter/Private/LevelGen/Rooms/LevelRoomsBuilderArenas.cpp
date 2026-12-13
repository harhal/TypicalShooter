// ALevelRoomsBuilder: arenas and bonus elevators (LevelRooms R9, R10, R11).

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "ItemsContainer.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelSeeds.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelBonusElevator.h"
#include "LevelGen/Rooms/LevelElevatorCab.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "Enemies/EnemyCharacter.h"
#include "LevelGen/Rooms/LevelDoor.h"

void ALevelRoomsBuilder::SetUpArenas()
{
	FRandomStream Random(HashCombine(GetTypeHash(Layout.Seed), GetTypeHash(FStringView(TEXT("LevelRoomArenas")))));
	// Its own stream: the styles' waves do not shift the wave pool picks.
	FRandomStream StyleRandom(HashCombine(GetTypeHash(Layout.Seed), GetTypeHash(FStringView(TEXT("LevelRoomArenaWaves")))));
	for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
	{
		if (Layout.Blocks[Block].IsArena())
		{
			Arenas.Add(SpawnArena(Block, Random, StyleRandom));
		}
	}
	SetUpBlockArenas();
}

void ALevelRoomsBuilder::SetUpBlockArenas()
{
	// Their own streams: the arenas' picks stay the same.
	FRandomStream Random(HashCombine(GetTypeHash(Layout.Seed), GetTypeHash(FStringView(TEXT("LevelRoomBlockArenas")))));
	FRandomStream StyleRandom(HashCombine(GetTypeHash(Layout.Seed), GetTypeHash(FStringView(TEXT("LevelRoomBlockArenaWaves")))));
	TArray<int32> Hosts;
	for (const FLevelArenaPuzzle& Puzzle : Layout.Puzzles)
	{
		const ELevelRoomKind Kind = Layout.Blocks[Puzzle.Block].Kind;
		if (Kind == ELevelRoomKind::Corridor || Kind == ELevelRoomKind::Normal)
		{
			Hosts.AddUnique(Puzzle.Block);
		}
	}
	Hosts.Sort();
	for (const int32 Block : Hosts)
	{
		BlockArenas.Add(SpawnArena(Block, Random, StyleRandom, true));
	}
}

TArray<FLevelCell> ALevelRoomsBuilder::GetArenaWallCells() const
{
	TArray<FLevelCell> Cells;
	for (const TArray<FArenaWallSpot>* Spots : {&ArenaDecor, &FreeArenaWalls})
	{
		for (const FArenaWallSpot& Spot : *Spots)
		{
			Cells.AddUnique(Spot.Cell);
		}
	}
	return Cells;
}

ALevelArena* ALevelRoomsBuilder::SpawnArena(const int32 Block, FRandomStream& Random, FRandomStream& StyleRandom, const bool bOnlyFollowUps)
{
	const TArray<FLevelCell>& Cells = Layout.Blocks[Block].Cells;
	const FTransform Transform(Geometry.GetCellLocation(Cells[0]));
	ALevelArena* Arena = GetWorld()->SpawnActorDeferred<ALevelArena>(ALevelArena::StaticClass(), Transform, this);
	Arena->Cells = Cells;
	for (const FLevelRamp& Ramp : Layout.Blocks[Block].Ramps)
	{
		Arena->RampCells.Add(Ramp.Cell);
	}
	Arena->Geometry = Geometry;
	Arena->SpawnPoints = GetSpawnPoints(Block);
	const TArray<FLevelArenaWaves>& Pool = Biome->Rooms.ArenaWavePool;
	// Rolled for every arena, so the picks do not depend on an empty pool.
	const int32 Pick = Random.RandRange(0, FMath::Max(0, Pool.Num() - 1));
	if (Pool.IsValidIndex(Pick))
	{
		Arena->Waves = Pool[Pick].Waves;
	}
	ApplyArenaStyle(*Arena, Block, StyleRandom);
	for (const int32 DoorIndex : Layout.GetDoorsOf(Block))
	{
		ALevelDoor* Door = Doors.IsValidIndex(DoorIndex) ? Doors[DoorIndex].Get() : nullptr;
		const ELevelDoorState State = Layout.Doors[DoorIndex].State;
		// A follow-up-only arena locks every door of its block but its reward rooms' sealed walls.
		if (Door && (bOnlyFollowUps ? State != ELevelDoorState::Secret : State == ELevelDoorState::Arena))
		{
			Arena->Doors.Add(Door);
		}
	}
	for (int32 Index = 0; Index < Layout.Rewards.Num(); ++Index)
	{
		const FLevelRewardSpot& Reward = Layout.Rewards[Index];
		// Base and secret rewards come with the first fight (the secret one behind its wall); the upgraded one with its
		// puzzle, an elevator's after its boss.
		if (Reward.Block == Block && (Reward.Kind == ELevelRewardKind::Base || Reward.Kind == ELevelRewardKind::Secret))
		{
			Arena->Rewards.Add({Geometry.GetCellLocation(Reward.Cell), Reward.Quality, LevelSeeds::MakeContainerSeed(Layout.Seed, Index)});
		}
	}
	Arena->bOnlyFollowUps = bOnlyFollowUps;
	Arena->LootTable = Biome->LootTable;
	Arena->LootLevel = GetLootLevel();
	Arena->EnemyLevel = GetEnemyLevel();
	Arena->ContainerClass = Biome->ContainerClass.LoadSynchronous();
	Arena->FinishSpawning(Transform);
	return Arena;
}

void ALevelRoomsBuilder::SetUpBonusElevator(const FLevelBonusElevator& Spot, ALevelExit* Exit, FRandomStream& Random)
{
	const int32 ArenaIndex = Arenas.IndexOfByPredicate([this, &Spot](const ALevelArena* Arena)
	{
		return IsValid(Arena) && Arena->Cells == Layout.Blocks[Spot.Arena].Cells;
	});
	const FLevelCell Cell = Layout.GetElevatorCell(Spot.Block);
	const FTransform Transform(Geometry.GetCellLocation(Cell));
	ALevelBonusElevator* Elevator = GetWorld()->SpawnActorDeferred<ALevelBonusElevator>(ALevelBonusElevator::StaticClass(), Transform, this);
	Elevator->Arena = Arenas.IsValidIndex(ArenaIndex) ? Arenas[ArenaIndex].Get() : nullptr;
	Elevator->Cell = Cell;
	Elevator->Geometry = Geometry;
	const int32 DoorIndex = Layout.FindDoor(Spot.Block, Spot.Arena);
	Elevator->Door = Doors.IsValidIndex(DoorIndex) ? Doors[DoorIndex].Get() : nullptr;
	Elevator->Exit = Exit;
	const TObjectPtr<ALevelElevatorCab>* Cab = ElevatorCabs.FindByPredicate([&Transform](const ALevelElevatorCab* Item)
	{
		return IsValid(Item) && Item->GetActorLocation().Equals(Transform.GetLocation(), 1.0);
	});
	Elevator->Cab = Cab ? Cab->Get() : nullptr;
	Elevator->BossClass = Biome->Rooms.BossClass.LoadSynchronous();
	// Kept so the stream stays as it was (the extra wave is the elevator puzzle's follow-up now).
	Random.RandRange(0, FMath::Max(0, Biome->Rooms.ArenaWavePool.Num() - 1));
	const int32 RewardIndex = Layout.Rewards.IndexOfByPredicate([&Spot](const FLevelRewardSpot& Reward)
	{
		return Reward.Block == Spot.Arena && Reward.Kind == ELevelRewardKind::Elevator;
	});
	Elevator->Reward = {Geometry.GetCellLocation(Cell), Spot.Quality, LevelSeeds::MakeContainerSeed(Layout.Seed, RewardIndex)};
	Elevator->LootTable = Biome->LootTable;
	Elevator->LootLevel = GetLootLevel();
	Elevator->ContainerClass = Biome->ContainerClass.LoadSynchronous();
	Elevator->FinishSpawning(Transform);
	BonusElevators.Add(Elevator);
}
