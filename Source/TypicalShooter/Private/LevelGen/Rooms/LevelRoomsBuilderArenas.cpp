// ALevelRoomsBuilder: arenas (LevelRooms R9, R10).

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "ItemsContainer.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelBuilder.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelDoor.h"

void ALevelRoomsBuilder::SetUpArenas()
{
	FRandomStream Random(HashCombine(GetTypeHash(Layout.Seed), GetTypeHash(FStringView(TEXT("LevelRoomArenas")))));
	for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
	{
		if (Layout.Blocks[Block].IsArena())
		{
			Arenas.Add(SpawnArena(Block, Random));
		}
	}
}

ALevelArena* ALevelRoomsBuilder::SpawnArena(const int32 Block, FRandomStream& Random)
{
	const TArray<FLevelCell>& Cells = Layout.Blocks[Block].Cells;
	const FTransform Transform(Geometry.GetCellLocation(Cells[0]));
	ALevelArena* Arena = GetWorld()->SpawnActorDeferred<ALevelArena>(ALevelArena::StaticClass(), Transform, this);
	Arena->Cells = Cells;
	Arena->Geometry = Geometry;
	const TArray<FLevelArenaWaves>& Pool = Biome->Rooms.ArenaWavePool;
	// Rolled for every arena, so the picks do not depend on an empty pool.
	const int32 Pick = Random.RandRange(0, FMath::Max(0, Pool.Num() - 1));
	if (Pool.IsValidIndex(Pick))
	{
		Arena->Waves = Pool[Pick].Waves;
	}
	for (const int32 DoorIndex : Layout.GetDoorsOf(Block))
	{
		ALevelDoor* Door = Doors.IsValidIndex(DoorIndex) ? Doors[DoorIndex].Get() : nullptr;
		const ELevelDoorState State = Layout.Doors[DoorIndex].State;
		if (Door && State == ELevelDoorState::Arena)
		{
			Arena->Doors.Add(Door);
		}
		else if (Door && State == ELevelDoorState::Secret)
		{
			Arena->SecretDoors.Add(Door);
		}
	}
	for (int32 Index = 0; Index < Layout.Rewards.Num(); ++Index)
	{
		const FLevelRewardSpot& Reward = Layout.Rewards[Index];
		// An elevator's reward comes after its boss.
		if (Reward.Arena == Block && Reward.Kind != ELevelRewardKind::Elevator)
		{
			Arena->Rewards.Add({Geometry.GetCellLocation(Reward.Cell), Reward.Quality, ALevelBuilder::MakeContainerSeed(Layout.Seed, Index)});
		}
	}
	Arena->LootTable = Biome->LootTable;
	Arena->LootLevel = FMath::Clamp(Biome->LootLevel, 1, 100);
	Arena->ContainerClass = Biome->ContainerClass.LoadSynchronous();
	Arena->FinishSpawning(Transform);
	return Arena;
}
