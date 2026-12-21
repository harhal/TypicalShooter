// ALevelRoomsBuilder: arena puzzles (ArenaPuzzles R1, R2, R4, R8, R9) — triggers in their planned slots (PuzzleSlots R9), the state of what it opens linked to it. Server.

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
#include "LevelGen/States/LevelPowerLampsComponent.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "LevelGen/Tiles/LevelSlotObject.h"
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
		// No slots for any trigger (LevelGenerationRules B9): what it would open works without it (TileStates R31).
		Puzzles.Add(ArenaPuzzles::HasNoTriggers(Layout.Puzzles[Index].Spec) ? nullptr : SpawnPuzzle(Index));
	}
	LinkMechanisms();
	MakeWallsDestructible();
}

bool ALevelRoomsBuilder::HasPuzzle(const int32 Reward) const
{
	return Layout.Puzzles.ContainsByPredicate([Reward](const FLevelArenaPuzzle& Puzzle)
	{
		return Puzzle.Reward == Reward && !ArenaPuzzles::HasNoTriggers(Puzzle.Spec);
	});
}

void ALevelRoomsBuilder::MakeWallsDestructible()
{
	for (int32 Index = 0; Index < Layout.Rewards.Num(); ++Index)
	{
		const FLevelRewardSpot& Reward = Layout.Rewards[Index];
		if (Reward.Kind != ELevelRewardKind::RewardRoom || HasPuzzle(Index))
		{
			continue;
		}
		const int32 Door = LevelRoomsBuilderPuzzles::FindDeadEndDoor(Layout, Reward.Cell, Reward.Block);
		const bool bMechanism = Layout.Mechanisms.ContainsByPredicate([Door](const FLevelMechanismSpot& Spot) { return Spot.Door == Door; });
		if (!bMechanism && Doors.IsValidIndex(Door) && IsValid(Doors[Door]))
		{
			Doors[Door]->MakeDestructible();
		}
	}
}

AArenaPuzzle* ALevelRoomsBuilder::SpawnPuzzle(const int32 Index)
{
	const FLevelArenaPuzzle& Spot = Layout.Puzzles[Index];
	const EArenaTriggerKind Kind = ArenaPuzzles::GetTriggerKind(Spot.Spec.Kind);
	const FTransform Transform(GetPuzzleLocation(Index));
	ALevelArena* Arena = FindArena(Spot.Block);
	AArenaPuzzle* Puzzle = GetWorld()->SpawnActorDeferred<AArenaPuzzle>(AArenaPuzzle::StaticClass(), Transform, this);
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
	if (Layout.Rewards.IsValidIndex(Spot.Reward) && Layout.Rewards[Spot.Reward].Kind == ELevelRewardKind::Upgraded)
	{
		LinkReward(Spot.Reward, *Puzzle->GetStates());
	}
	else if (ULevelStateComponent* Target = FindPuzzleTarget(Spot))
	{
		Target->AddSource(Puzzle->GetStates());
	}
	return Puzzle;
}

UClass* ALevelRoomsBuilder::PickTrigger(const EArenaTriggerKind Kind, const int32 Block, const int32 Index)
{
	return PickSlotObject(LevelSlotObjects::FromTrigger(Kind), GetRoomStyle(Block), Index);
}

AArenaPuzzleTrigger* ALevelRoomsBuilder::SpawnTrigger(const EArenaTriggerKind Kind, const FTransform& Transform, const int32 Block)
{
	const ULevelArenaStyle* Style = GetArenaStyle(Block);
	UClass* Class = PickTrigger(Kind, Block, PuzzleTriggers.Num());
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

int32 ALevelRoomsBuilder::FindPuzzleDoor(const FLevelArenaPuzzle& Puzzle) const
{
	return Layout.Rewards.IsValidIndex(Puzzle.Reward)
		? LevelRoomsBuilderPuzzles::FindDeadEndDoor(Layout, Layout.Rewards[Puzzle.Reward].Cell, Puzzle.Block)
		: Puzzle.Door;
}

FVector ALevelRoomsBuilder::GetPuzzleLocation(const int32 Index) const
{
	const FLevelArenaPuzzle& Puzzle = Layout.Puzzles[Index];
	const int32 Mechanism = Layout.Mechanisms.IndexOfByPredicate([Index](const FLevelMechanismSpot& Spot) { return Spot.PoweredBy == Index; });
	if (Mechanism != INDEX_NONE)
	{
		return MechanismPlaces[Mechanism].GetLocation();
	}
	const bool bReward = Layout.Rewards.IsValidIndex(Puzzle.Reward);
	const int32 Door = FindPuzzleDoor(Puzzle);
	if (bReward && (Layout.Rewards[Puzzle.Reward].Kind == ELevelRewardKind::Upgraded || !Layout.Doors.IsValidIndex(Door)))
	{
		return GetRewardLocation(Puzzle.Reward);
	}
	if (!Layout.Doors.IsValidIndex(Door))
	{
		return Geometry.GetCellLocation(Layout.Blocks[Puzzle.Block].Cells[0]);
	}
	const FLevelDoor& Opened = Layout.Doors[Door];
	return Geometry.GetCellLocation(Opened.BlockA == Puzzle.Block ? Opened.Cell : Opened.GetOtherCell());
}

void ALevelRoomsBuilder::LinkReward(const int32 Reward, ULevelStateComponent& Source)
{
	ULevelRewardPointComponent* Point = GetRewardPoint(Reward);
	ALevelArena* Arena = FindArena(Layout.Rewards[Reward].Block);
	if (!Point || !Arena)
	{
		return;
	}
	Point->GetStates().AddSource(&Source);
	Arena->GiveWhenPowered(MakeReward(Reward));
	RewardLinks.Add({Reward, &Source});
	ShowRewardLinks();
}

void ALevelRoomsBuilder::ShowRewardLinks() const
{
	TMap<ULevelPowerLampsComponent*, TArray<ULevelStateComponent*>> Rows;
	for (const FLevelRewardLink& Link : RewardLinks)
	{
		const ULevelRewardPointComponent* Point = Layout.Rewards.IsValidIndex(Link.Reward) ? GetRewardPoint(Link.Reward) : nullptr;
		ULevelPowerLampsComponent* Lamps = Point && Link.Source ? Point->FindPowerLamps() : nullptr;
		if (Lamps)
		{
			Rows.FindOrAdd(Lamps).Add(Link.Source);
		}
	}
	for (const auto& Row : Rows)
	{
		Row.Key->ShowSources(Row.Value);
	}
}

void ALevelRoomsBuilder::OnRep_RewardLinks()
{
	ShowRewardLinks();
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

ALevelBonusElevator* ALevelRoomsBuilder::FindBonusElevator(const int32 Block) const
{
	if (!Layout.Blocks.IsValidIndex(Block))
	{
		return nullptr;
	}
	const FLevelCell Cell = Layout.GetElevatorCell(Block);
	const TObjectPtr<ALevelBonusElevator>* Elevator = BonusElevators.FindByPredicate([&Cell](const ALevelBonusElevator* Item)
	{
		return IsValid(Item) && Item->Cell == Cell;
	});
	return Elevator ? Elevator->Get() : nullptr;
}

ULevelStateComponent* ALevelRoomsBuilder::FindPuzzleTarget(const FLevelArenaPuzzle& Puzzle) const
{
	if (Layout.Rewards.IsValidIndex(Puzzle.Reward) && Layout.Rewards[Puzzle.Reward].Kind == ELevelRewardKind::Elevator)
	{
		const ALevelBonusElevator* Elevator = FindBonusElevator(Layout.GetBlockAt(Layout.Rewards[Puzzle.Reward].Cell));
		return Elevator ? Elevator->GetStates() : nullptr;
	}
	const int32 Door = FindPuzzleDoor(Puzzle);
	return Doors.IsValidIndex(Door) && IsValid(Doors[Door]) ? Doors[Door]->GetStates() : nullptr;
}
