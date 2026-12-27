// ALevelRoomsBuilder: arenas, bonus elevators and the key card (LevelRooms R9, R10, R11; BossArena R7).

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "Enemies/EnemyCharacter.h"
#include "ItemsContainer.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/LevelKeyCard.h"
#include "LevelGen/LevelSeeds.h"
#include "LevelGen/LevelTier.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelBonusElevator.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelElevatorCab.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "LevelGen/Tiles/LevelTilePointComponents.h"
#include "LevelGen/Tiles/LevelTileRole.h"
#include "TypicalShooter.h"

void ALevelRoomsBuilder::SetUpArenas()
{
	FRandomStream Random = LevelSeeds::MakeStream(Layout.Seed, ELevelSeedStream::LevelRoomArenas);
	// Its own stream: the styles' waves do not shift the wave pool picks.
	FRandomStream StyleRandom = LevelSeeds::MakeStream(Layout.Seed, ELevelSeedStream::LevelRoomArenaWaves);
	for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
	{
		if (Layout.Blocks[Block].IsArena())
		{
			Arenas.Add(SpawnArena(Block, Random, StyleRandom));
		}
	}
	SetUpBlockArenas();
}

void ALevelRoomsBuilder::SetUpKeyCard()
{
	const int32 Reward = Layout.Rewards.IndexOfByPredicate([](const FLevelRewardSpot& Spot) { return Spot.Kind == ELevelRewardKind::Boss; });
	const ALevelArena* Arena = Reward != INDEX_NONE ? FindArena(Layout.BossArena) : nullptr;
	if (!Arena)
	{
		return;
	}
	const ULevelGenSettings& Settings = ULevelGenSettings::Get();
	UClass* CardClass = Settings.KeyCardClass.LoadSynchronous();
	if (!CardClass)
	{
		UE_LOG(LogTypicalShooter, Error, TEXT("%s: no key card class in the level generation settings, the exits need none"), *GetName());
		return;
	}
	const ULevelRewardPointComponent* Point = GetRewardPoint(Reward);
	const FQuat Facing = Point ? Point->GetComponentQuat() : FQuat::Identity;
	const FTransform Transform(Facing, GetRewardLocation(Reward) + Facing.RotateVector(Settings.KeyCardOffset));
	KeyCard = GetWorld()->SpawnActorDeferred<ALevelKeyCard>(CardClass, Transform, this);
	KeyCard->GetStates()->AddSource(Arena->GetClearedPower());
	KeyCard->FinishSpawning(Transform);
	for (const ALevelExit* Exit : Exits)
	{
		if (IsValid(Exit))
		{
			Exit->GetStates()->AddSource(KeyCard->GetStates());
		}
	}
}

void ALevelRoomsBuilder::SetUpBlockArenas()
{
	// Their own streams: the arenas' picks stay the same.
	FRandomStream Random = LevelSeeds::MakeStream(Layout.Seed, ELevelSeedStream::LevelRoomBlockArenas);
	FRandomStream StyleRandom = LevelSeeds::MakeStream(Layout.Seed, ELevelSeedStream::LevelRoomBlockArenaWaves);
	TArray<int32> Hosts;
	auto AddHost = [this, &Hosts](const int32 Block)
	{
		const ELevelRoomKind Kind = Layout.Blocks[Block].Kind;
		if (Kind == ELevelRoomKind::Corridor)
		{
			Hosts.AddUnique(Block);
		}
	};
	for (const FLevelArenaPuzzle& Puzzle : Layout.Puzzles)
	{
		AddHost(Puzzle.Block);
	}
	for (const FLevelRewardSpot& Reward : Layout.Rewards)
	{
		AddHost(Reward.Block);
	}
	Hosts.Sort();
	for (const int32 Block : Hosts)
	{
		BlockArenas.Add(SpawnArena(Block, Random, StyleRandom, true));
	}
}

TSubclassOf<AEnemyCharacter> ALevelRoomsBuilder::GetBossClass() const
{
	const ULevelTier* Tier = Biome ? Biome->Tier.Get() : nullptr;
	return Tier ? Tier->BossClass.LoadSynchronous() : nullptr;
}

ALevelArena* ALevelRoomsBuilder::SpawnArena(const int32 Block, FRandomStream& Random, FRandomStream& StyleRandom, const bool bOnlyFollowUps)
{
	const TArray<FLevelCell>& Cells = Layout.Blocks[Block].Cells;
	const FTransform Transform(Geometry.GetCellLocation(Cells[0]));
	ALevelArena* Arena = GetWorld()->SpawnActorDeferred<ALevelArena>(ALevelArena::StaticClass(), Transform, this);
	Arena->Cells = Cells;
	Arena->AirCells = Layout.Blocks[Block].Air;
	for (const FLevelRamp& Ramp : Layout.Blocks[Block].Ramps)
	{
		Arena->RampCells.Add(Ramp.Cell);
	}
	Arena->Geometry = Geometry;
	Arena->SpawnPoints = GetSpawnPoints(Block);
	Arena->FirstWaveDelay = ULevelGenSettings::Get().FirstWaveDelay;
	Arena->WaveDelay = ULevelGenSettings::Get().WaveDelay;
	Arena->bOnlyFollowUps = bOnlyFollowUps;
	// Kept so the stream stays as it was (the waves come from the arena style's encounter).
	Random.RandRange(0, 0);
	ApplyArenaStyle(*Arena, Block, StyleRandom);
	for (const int32 DoorIndex : Layout.GetDoorsOf(Block))
	{
		ALevelDoor* Door = Doors.IsValidIndex(DoorIndex) ? Doors[DoorIndex].Get() : nullptr;
		const ELevelDoorState State = Layout.Doors[DoorIndex].State;
		// A bonus elevator's door is held open by its boss fight only. A follow-up-only arena locks every door of its block but its reward rooms' sealed walls.
		if (Door && (bOnlyFollowUps ? State != ELevelDoorState::RewardRoomWall : State == ELevelDoorState::Arena || State == ELevelDoorState::Elevator))
		{
			Arena->Doors.Add(Door);
			const FLevelBlock& Behind = Layout.Blocks[Layout.Doors[DoorIndex].GetOtherBlock(Block)];
			TArray<FLevelCell>& BehindCells = Arena->CellsBehindDoors.Add(Door, Behind.Cells);
			BehindCells.Append(Behind.Air);
		}
	}
	for (int32 Index = 0; Index < Layout.Mechanisms.Num(); ++Index)
	{
		if (Layout.GetBlockAt(Layout.Mechanisms[Index].Cell) == Block && Mechanisms.IsValidIndex(Index) && Mechanisms[Index])
		{
			Arena->Objects.Add(Mechanisms[Index]->GetStates());
		}
	}
	for (int32 Index = 0; Index < Layout.Rewards.Num(); ++Index)
	{
		const FLevelRewardSpot& Reward = Layout.Rewards[Index];
		// Base and reward room rewards come with the first fight (the reward room one behind its wall); the upgraded one with its
		// puzzle, if it has one (TileStates R31), an elevator's after its boss.
		const bool bWithFight = Reward.Kind == ELevelRewardKind::Base || Reward.Kind == ELevelRewardKind::Boss || Reward.Kind == ELevelRewardKind::RewardRoom
			|| (Reward.Kind == ELevelRewardKind::Upgraded && !HasPuzzle(Index));
		if (Reward.Block == Block && bWithFight)
		{
			Arena->Rewards.Add(MakeReward(Index));
		}
	}
	Arena->LootTable = Biome->LootTable;
	Arena->LootLevel = GetLootLevel();
	Arena->EnemyLevel = GetEnemyLevel();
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
	Elevator->BossClass = GetBossClass();
	// Kept so the stream stays as it was (the extra wave is the elevator puzzle's follow-up now).
	Random.RandRange(0, 0);
	const int32 RewardIndex = Layout.Rewards.IndexOfByPredicate([&Spot](const FLevelRewardSpot& Reward)
	{
		return Reward.Block == Spot.Arena && Reward.Kind == ELevelRewardKind::Elevator;
	});
	if (Layout.Rewards.IsValidIndex(RewardIndex))
	{
		Elevator->Reward = MakeReward(RewardIndex);
		Elevator->Reward.Quality = Spot.Quality;
	}
	Elevator->LootTable = Biome->LootTable;
	Elevator->LootLevel = GetLootLevel();
	Elevator->FinishSpawning(Transform);
	if (IsValid(Elevator->Arena))
	{
		// Not before the arena is cleared, even with a full mechanism or no other source (TileStates R31, R33).
		Elevator->GetStates()->AddSource(Elevator->Arena->GetClearedPower());
	}
	BonusElevators.Add(Elevator);
}
