// ALevelRoomsBuilder: arenas, bonus elevators and the key card (LevelRooms R9, R10, R11; BossArena R7a, R18).

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "Enemies/EnemyCharacter.h"
#include "ItemsContainer.h"
#include "Enemies/KeyCardMountComponent.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/LevelKeyCard.h"
#include "LevelGen/LevelSeeds.h"
#include "Run/RunDefinition.h"
#include "LevelGen/Rooms/LevelArena.h"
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
	ALevelArena* Arena = FindArena(Layout.BossArena);
	if (!Arena || !GetBossClass() || !AEnemyWaveSpawner::AreWavesEnabled())
	{
		return; // no boss, no card: the exits work at once (BossArena R18)
	}
	SetExitsNeedCard(true);
	Arena->GetEnemyCameDelegate().AddWeakLambda(this, [this, Arena](AEnemyCharacter& Boss) { HangKeyCard(Boss, *Arena); });
	Arena->GetFightOverDelegate().AddWeakLambda(this, [this](ALevelArena*)
	{
		if (!KeyCard)
		{
			SetExitsNeedCard(false); // nobody brought it
		}
	});
}

void ALevelRoomsBuilder::HangKeyCard(AEnemyCharacter& Boss, const ALevelArena& Arena)
{
	UKeyCardMountComponent* Mount = Boss.FindComponentByClass<UKeyCardMountComponent>();
	UClass* CardClass = ULevelGenSettings::Get().KeyCardClass.LoadSynchronous();
	if (KeyCard || !Mount || !CardClass)
	{
		UE_CLOG(!KeyCard, LogTypicalShooter, Error, TEXT("%s: no mount for the key card on %s or no key card class in the settings, the exits will need none"), *GetName(), *Boss.GetName());
		return;
	}
	KeyCard = GetWorld()->SpawnActorDeferred<ALevelKeyCard>(CardClass, Mount->GetComponentTransform(), this);
	KeyCard->HangOn(*Mount, Arena.GetCardFloor());
	KeyCard->FinishSpawning(Mount->GetComponentTransform());
	for (const ALevelExit* Exit : Exits)
	{
		if (IsValid(Exit))
		{
			Exit->GetStates()->AddSource(KeyCard->GetStates());
		}
	}
}

void ALevelRoomsBuilder::SetExitsNeedCard(const bool bNeed) const
{
	for (const ALevelExit* Exit : Exits)
	{
		if (IsValid(Exit))
		{
			Exit->GetStates()->SetNeedsPower(bNeed);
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
	const TOptional<FRunLevel> Level = GetRunLevel(LevelNumber);
	return Level ? Level->BossClass.LoadSynchronous() : nullptr;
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
		// A follow-up-only arena locks every door of its block but its reward rooms' sealed walls.
		if (Door && (bOnlyFollowUps ? State != ELevelDoorState::RewardRoomWall : State == ELevelDoorState::Arena))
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
		// puzzle, if it has one (TileStates R31).
		const bool bWithFight = Reward.Kind == ELevelRewardKind::Base || Reward.Kind == ELevelRewardKind::Boss || Reward.Kind == ELevelRewardKind::RewardRoom
			|| (Reward.Kind == ELevelRewardKind::Upgraded && !HasPuzzle(Index));
		if (Reward.Block == Block && bWithFight)
		{
			Arena->Rewards.Add(MakeReward(Index));
		}
	}
	Arena->LootLevel = GetLootLevel();
	Arena->EnemyLevel = GetEnemyLevel();
	Arena->FinishSpawning(Transform);
	return Arena;
}
