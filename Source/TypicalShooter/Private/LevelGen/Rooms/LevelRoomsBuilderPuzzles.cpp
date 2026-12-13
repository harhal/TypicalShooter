// ALevelRoomsBuilder: arena puzzles (ArenaPuzzles R1, R2, R4, R8, R9) — triggers in their planned slots (PuzzleSlots R9), the puzzle with
// its lamps over its reward, the reward opened when it is solved. Server.

#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelSeeds.h"
#include "LevelGen/LevelGeometry.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelBonusElevator.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/Puzzles/ArenaButtonTrigger.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/Rooms/Puzzles/ArenaShotTrigger.h"
#include "Enemies/EnemyCharacter.h"

namespace LevelRoomsBuilderPuzzles
{
	UClass* GetTriggerClass(const FLevelRoomsBiome& Rooms, const EArenaTriggerKind Kind)
	{
		switch (Kind)
		{
		case EArenaTriggerKind::Target:
			return Rooms.TargetTrigger.IsNull() ? AArenaTargetTrigger::StaticClass() : Rooms.TargetTrigger.LoadSynchronous();
		case EArenaTriggerKind::Destructible:
			return Rooms.DestructibleTrigger.IsNull() ? AArenaDestructibleTrigger::StaticClass() : Rooms.DestructibleTrigger.LoadSynchronous();
		case EArenaTriggerKind::Button:
			return Rooms.ButtonTrigger.IsNull() ? AArenaButtonTrigger::StaticClass() : Rooms.ButtonTrigger.LoadSynchronous();
		default:
			return nullptr;
		}
	}

	/** The door between a dead end room holding Cell and its arena; INDEX_NONE if none. */
	int32 FindDeadEndDoor(const FLevelRoomLayout& Layout, const FLevelCell& Cell, const int32 Arena)
	{
		return Layout.FindDoor(Layout.GetBlockAt(Cell), Arena);
	}
}

ALevelArena* ALevelRoomsBuilder::FindArena(const int32 Block) const
{
	if (!Layout.Blocks.IsValidIndex(Block))
	{
		return nullptr;
	}
	auto IsOf = [this, Block](const ALevelArena* Arena) { return IsValid(Arena) && Arena->Cells == Layout.Blocks[Block].Cells; };
	const TObjectPtr<ALevelArena>* Found = Arenas.FindByPredicate(IsOf);
	Found = Found ? Found : BlockArenas.FindByPredicate(IsOf);
	return Found ? Found->Get() : nullptr;
}

void ALevelRoomsBuilder::SetUpPuzzles()
{
	for (int32 Index = 0; Index < Layout.Puzzles.Num(); ++Index)
	{
		// No slots for any trigger (LevelGenerationRules B9): a reward room gets a destructible wall, an upgraded reward or a
		// bonus elevator no puzzle - it stays shut (no reward).
		const FArenaPuzzleSpec& Spec = Layout.Puzzles[Index].Spec;
		const bool bNoTriggers = ArenaPuzzles::GetTriggerKind(Spec.Kind) != EArenaTriggerKind::Mechanism && Spec.TriggerCount <= 0;
		Puzzles.Add(MakeWallDestructible(Index) || bNoTriggers ? nullptr : SpawnPuzzle(Index));
	}
}

bool ALevelRoomsBuilder::MakeWallDestructible(const int32 Index)
{
	// A reward room whose puzzle found no slots is closed by a wall to shoot through (LevelGenerationRules A8).
	const FLevelArenaPuzzle& Spot = Layout.Puzzles[Index];
	const FLevelRewardSpot& Reward = Layout.Rewards[Spot.Reward];
	const bool bNoSlots = ArenaPuzzles::GetTriggerKind(Spot.Spec.Kind) != EArenaTriggerKind::Mechanism
		&& (!PuzzleTriggerSpots.IsValidIndex(Index) || PuzzleTriggerSpots[Index].IsEmpty());
	if (!bNoSlots || Reward.Kind != ELevelRewardKind::Secret)
	{
		return false;
	}
	const int32 DoorIndex = LevelRoomsBuilderPuzzles::FindDeadEndDoor(Layout, Reward.Cell, Spot.Block);
	if (!Doors.IsValidIndex(DoorIndex) || !IsValid(Doors[DoorIndex]))
	{
		return false;
	}
	Doors[DoorIndex]->MakeDestructible();
	return true;
}

AArenaPuzzle* ALevelRoomsBuilder::SpawnPuzzle(const int32 Index)
{
	const FLevelArenaPuzzle& Spot = Layout.Puzzles[Index];
	ALevelArena* Arena = FindArena(Spot.Block);
	const FTransform Transform = GetLampTransform(Spot);
	UClass* Class = Biome->Rooms.PuzzleClass.IsNull() ? AArenaPuzzle::StaticClass() : Biome->Rooms.PuzzleClass.LoadSynchronous();
	AArenaPuzzle* Puzzle = GetWorld()->SpawnActorDeferred<AArenaPuzzle>(Class ? Class : AArenaPuzzle::StaticClass(), Transform, this);
	Puzzle->Spec = Spot.Spec;
	Puzzle->Arena = Arena;
	const EArenaTriggerKind Kind = ArenaPuzzles::GetTriggerKind(Spot.Spec.Kind);
	if (Kind != EArenaTriggerKind::Mechanism && PuzzleTriggerSpots.IsValidIndex(Index))
	{
		for (const FTransform& Place : PuzzleTriggerSpots[Index])
		{
			if (AArenaPuzzleTrigger* Trigger = SpawnTrigger(Kind, Place, Spot.Block))
			{
				Puzzle->Triggers.Add(Trigger);
			}
		}
		// As many as found room (PuzzleSlots R8): the lamps count them.
		Puzzle->Spec.TriggerCount = Puzzle->Triggers.Num();
	}
	for (int32 Mechanism = 0; Mechanism < Layout.Mechanisms.Num(); ++Mechanism)
	{
		if (Layout.Mechanisms[Mechanism].Puzzle == Index && Mechanisms.IsValidIndex(Mechanism) && Mechanisms[Mechanism])
		{
			Puzzle->Mechanisms.Add(Mechanisms[Mechanism]);
		}
	}
	Puzzle->FollowUpWaves = MakeFollowUpWaves(Spot.Spec.FollowUp, Arena);
	Puzzle->FinishSpawning(Transform);
	Puzzle->GetSolvedDelegate().AddWeakLambda(this, [this, Index](AArenaPuzzle*) { OnPuzzleSolved(Index); });
	return Puzzle;
}

AArenaPuzzleTrigger* ALevelRoomsBuilder::SpawnTrigger(const EArenaTriggerKind Kind, const FTransform& Transform, const int32 Block)
{
	UClass* Class = LevelRoomsBuilderPuzzles::GetTriggerClass(Biome->Rooms, Kind);
	if (!Class)
	{
		return nullptr;
	}
	AArenaPuzzleTrigger* Trigger = GetWorld()->SpawnActorDeferred<AArenaPuzzleTrigger>(Class, Transform, this, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	const ULevelArenaStyle* Style = RoomStyles.IsValidIndex(Block) ? RoomStyles[Block].Get() : nullptr;
	Trigger->SetTint(GetRoomTheme(Style));
	if (AArenaDestructibleTrigger* Object = Cast<AArenaDestructibleTrigger>(Trigger))
	{
		// A look of the style's, else the biome's (PuzzleSlots R11), the same for the same level.
		FRandomStream Random(HashCombine(GetTypeHash(Layout.Seed), GetTypeHash(PuzzleTriggers.Num())));
		static const TArray<FArenaDestructibleVariant> None;
		if (const FArenaDestructibleVariant* Variant = ArenaDestructibleVariants::Pick(Style ? Style->DestructibleVariants : None,
			Biome->Rooms.DestructibleVariants, Random))
		{
			Object->SetVariant(*Variant);
		}
	}
	Trigger->FinishSpawning(Transform);
	PuzzleTriggers.Add(Trigger);
	return Trigger;
}

FTransform ALevelRoomsBuilder::GetLampTransform(const FLevelArenaPuzzle& Puzzle) const
{
	const FLevelRewardSpot& Reward = Layout.Rewards[Puzzle.Reward];
	const int32 DoorIndex = Reward.Kind == ELevelRewardKind::Upgraded ? INDEX_NONE
		: LevelRoomsBuilderPuzzles::FindDeadEndDoor(Layout, Reward.Cell, Puzzle.Block);
	if (!Layout.Doors.IsValidIndex(DoorIndex))
	{
		return FTransform(Geometry.GetCellLocation(Reward.Cell) + FVector(0.f, 0.f, RewardLampHeight));
	}
	// Over the door, along the wall, on the arena side.
	const FLevelDoor& Door = Layout.Doors[DoorIndex];
	FTransform Transform = Geometry.GetFaceTransform(Door.Cell, Door.Dir);
	const float DoorHeight = GetDefault<ALevelDoor>()->Size.Y;
	Transform.AddToTranslation(FVector(0.f, 0.f, DoorHeight + DoorLampGap));
	return Transform;
}

TArray<FEnemyWave> ALevelRoomsBuilder::MakeFollowUpWaves(const EArenaPuzzleFollowUp FollowUp, const ALevelArena* Arena) const
{
	if (FollowUp == EArenaPuzzleFollowUp::Wave && Arena && !Arena->Waves.IsEmpty())
	{
		return {Arena->Waves[0]};
	}
	const TSubclassOf<AEnemyCharacter> Boss = FollowUp == EArenaPuzzleFollowUp::Boss ? Biome->Rooms.BossClass.LoadSynchronous() : nullptr;
	if (Boss)
	{
		FEnemyWave Wave;
		Wave.Enemies.Add({Boss, 1});
		return {Wave};
	}
	return {};
}

void ALevelRoomsBuilder::OnPuzzleSolved(const int32 Index)
{
	const FLevelArenaPuzzle& Spot = Layout.Puzzles[Index];
	const FLevelRewardSpot& Reward = Layout.Rewards[Spot.Reward];
	if (Reward.Kind == ELevelRewardKind::Upgraded)
	{
		if (ALevelArena* Arena = FindArena(Spot.Block))
		{
			Arena->SpawnReward({GetRewardLocation(Spot.Reward), Reward.Quality, LevelSeeds::MakeContainerSeed(Layout.Seed, Spot.Reward)});
		}
	}
	else if (Reward.Kind == ELevelRewardKind::Secret)
	{
		const int32 DoorIndex = LevelRoomsBuilderPuzzles::FindDeadEndDoor(Layout, Reward.Cell, Spot.Block);
		if (Doors.IsValidIndex(DoorIndex) && IsValid(Doors[DoorIndex]))
		{
			Doors[DoorIndex]->Unseal();
		}
	}
	else if (Reward.Kind == ELevelRewardKind::Elevator)
	{
		const int32 Block = Layout.GetBlockAt(Reward.Cell);
		for (ALevelBonusElevator* Elevator : BonusElevators)
		{
			if (IsValid(Elevator) && Elevator->Cell == Layout.GetElevatorCell(Block))
			{
				Elevator->Unlock();
			}
		}
	}
}
