// ALevelRoomsBuilder: arena puzzles (ArenaPuzzles R1, R2, R4, R8, R9) — triggers in their planned slots (PuzzleSlots R9), the puzzle with
// its lamps over its reward, the state of what it opens linked to it. Server.

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "Enemies/EnemyCharacter.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelSeeds.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelBonusElevator.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/Rooms/Puzzles/ArenaShotTrigger.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "LevelGen/Tiles/LevelSlotObject.h"
#include "LevelGen/Tiles/LevelSlots.h"
#include "LevelGen/Tiles/LevelTilePointComponents.h"
#include "TypicalShooter.h"

namespace LevelRoomsBuilderPuzzles
{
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
		const bool bNoTriggers = ArenaPuzzles::HasNoTriggers(Layout.Puzzles[Index].Spec);
		Puzzles.Add(MakeWallDestructible(Index) || bNoTriggers ? nullptr : SpawnPuzzle(Index));
	}
}

bool ALevelRoomsBuilder::MakeWallDestructible(const int32 Index)
{
	// A reward room whose puzzle found no slots is closed by a wall to shoot through (LevelGenerationRules A8).
	const FLevelArenaPuzzle& Spot = Layout.Puzzles[Index];
	const FLevelRewardSpot& Reward = Layout.Rewards[Spot.Reward];
	const bool bNoSlots = !PuzzleTriggerSpots.IsValidIndex(Index) || PuzzleTriggerSpots[Index].IsEmpty();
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
	const EArenaTriggerKind Kind = ArenaPuzzles::GetTriggerKind(Spot.Spec.Kind);
	const ULevelRoomStyle* Style = GetRoomStyle(Spot.Block);
	UClass* Class = PickSlotObject(ELevelSlotKind::Lamps, Style, Index);
	// A puzzle without its triggers could not be solved: none then.
	if (!Class || !PickSlotObject(LevelSlotObjects::FromTrigger(Kind), Style, 0))
	{
		return nullptr;
	}
	FTransform Transform;
	if (!FindLampPlace(Spot, Transform))
	{
		UE_LOG(LogTypicalShooter, Warning, TEXT("Level puzzles: no lamp slot for puzzle %d (%s), it is left out"), Index,
			*StaticEnum<EArenaPuzzleKind>()->GetNameStringByValue(static_cast<int64>(Spot.Spec.Kind)));
		return nullptr;
	}
	ALevelArena* Arena = FindArena(Spot.Block);
	AArenaPuzzle* Puzzle = GetWorld()->SpawnActorDeferred<AArenaPuzzle>(Class, Transform, this);
	Puzzle->Spec = Spot.Spec;
	Puzzle->Arena = Arena;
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
	if (ULevelStateComponent* Target = FindPuzzleTarget(Spot))
	{
		Target->AddSource(Puzzle->GetStates());
	}
	return Puzzle;
}

AArenaPuzzleTrigger* ALevelRoomsBuilder::SpawnTrigger(const EArenaTriggerKind Kind, const FTransform& Transform, const int32 Block)
{
	const ULevelArenaStyle* Style = GetArenaStyle(Block);
	UClass* Class = PickSlotObject(LevelSlotObjects::FromTrigger(Kind), GetRoomStyle(Block), PuzzleTriggers.Num());
	if (!Class)
	{
		return nullptr;
	}
	AArenaPuzzleTrigger* Trigger = GetWorld()->SpawnActorDeferred<AArenaPuzzleTrigger>(Class, Transform, this, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	Trigger->SetTint(GetThemeColors());
	if (AArenaDestructibleTrigger* Object = Cast<AArenaDestructibleTrigger>(Trigger))
	{
		// A look of the arena style's (PuzzleSlots R11), the same for the same level.
		FRandomStream Random(HashCombine(GetTypeHash(Layout.Seed), GetTypeHash(PuzzleTriggers.Num())));
		static const TArray<FArenaDestructibleVariant> None;
		if (const FArenaDestructibleVariant* Variant = ArenaDestructibleVariants::Pick(Style ? Style->DestructibleVariants : None, None, Random))
		{
			Object->SetVariant(*Variant);
		}
	}
	Trigger->FinishSpawning(Transform);
	PuzzleTriggers.Add(Trigger);
	return Trigger;
}

bool ALevelRoomsBuilder::FindLampPlace(const FLevelArenaPuzzle& Puzzle, FTransform& OutPlace) const
{
	// On the tile giving the reward out, or on the door the puzzle opens (BiomeSettings R19).
	const FLevelRewardSpot& Reward = Layout.Rewards[Puzzle.Reward];
	const AActor* Carrier = nullptr;
	FVector Near = Geometry.GetCellLocation(Reward.Cell);
	if (Reward.Kind == ELevelRewardKind::Upgraded)
	{
		if (const ULevelRewardPointComponent* Point = GetRewardPoint(Puzzle.Reward))
		{
			Carrier = Point->GetOwner();
			Near = Point->GetComponentLocation();
		}
	}
	else
	{
		const int32 DoorIndex = LevelRoomsBuilderPuzzles::FindDeadEndDoor(Layout, Reward.Cell, Puzzle.Block);
		Carrier = Doors.IsValidIndex(DoorIndex) ? Doors[DoorIndex].Get() : nullptr;
	}
	if (!Carrier)
	{
		return false;
	}
	// A core has several rewards: the slot nearest to this one's point.
	double Best = TNumericLimits<double>::Max();
	for (const FLevelTileSlot& Slot : LevelSlots::Collect(Carrier->GetClass()))
	{
		const FTransform Place = Slot.Transform * Carrier->GetActorTransform();
		const double Distance = FVector::DistSquared(Place.GetLocation(), Near);
		if (Slot.Accepts(ELevelSlotKind::Lamps) && Distance < Best)
		{
			Best = Distance;
			OutPlace = Place;
		}
	}
	return Best < TNumericLimits<double>::Max();
}

TArray<FEnemyWave> ALevelRoomsBuilder::MakeFollowUpWaves(const EArenaPuzzleFollowUp FollowUp, const ALevelArena* Arena) const
{
	if (FollowUp == EArenaPuzzleFollowUp::Wave && Arena && !Arena->Waves.IsEmpty())
	{
		return {Arena->Waves[0]};
	}
	const TSubclassOf<AEnemyCharacter> Boss = FollowUp == EArenaPuzzleFollowUp::Boss ? GetBossClass() : nullptr;
	if (Boss)
	{
		FEnemyWave Wave;
		Wave.Enemies.Add({Boss, 1});
		return {Wave};
	}
	return {};
}

ULevelStateComponent* ALevelRoomsBuilder::FindPuzzleTarget(const FLevelArenaPuzzle& Puzzle) const
{
	const FLevelRewardSpot& Reward = Layout.Rewards[Puzzle.Reward];
	if (Reward.Kind == ELevelRewardKind::Upgraded)
	{
		ULevelRewardPointComponent* Point = GetRewardPoint(Puzzle.Reward);
		ALevelArena* Arena = FindArena(Puzzle.Block);
		if (!Point || !Arena)
		{
			return nullptr;
		}
		Arena->GiveWhenPowered(MakeReward(Puzzle.Reward));
		return &Point->GetStates();
	}
	if (Reward.Kind == ELevelRewardKind::Elevator)
	{
		const FLevelCell Cell = Layout.GetElevatorCell(Layout.GetBlockAt(Reward.Cell));
		const TObjectPtr<ALevelBonusElevator>* Elevator = BonusElevators.FindByPredicate([&Cell](const ALevelBonusElevator* Item)
		{
			return IsValid(Item) && Item->Cell == Cell;
		});
		return Elevator ? (*Elevator)->GetStates() : nullptr;
	}
	const int32 Door = LevelRoomsBuilderPuzzles::FindDeadEndDoor(Layout, Reward.Cell, Puzzle.Block);
	return Doors.IsValidIndex(Door) && IsValid(Doors[Door]) ? Doors[Door]->GetStates() : nullptr;
}
