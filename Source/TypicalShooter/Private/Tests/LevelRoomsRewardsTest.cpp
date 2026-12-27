// Tests for arena rewards and bonuses (LevelRooms R10, R11, R16).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"

namespace LevelRoomsRewardsTest
{
	struct FCounts
	{
		int32 Upgraded = 0;
		int32 RewardRoom = 0;
		int32 Elevator = 0;
		int32 ExtraWaves = 0;
	};

	/** A small arena's quality, else a big arena's (corridors / normal rooms hosting reward rooms too). */
	int32 BaseQuality(const FLevelRoomsParams& Params, const FLevelBlock& Host)
	{
		return Host.Kind == ELevelRoomKind::SmallArena ? Params.SmallArenaQuality : Params.BigArenaQuality;
	}

	/** Reward rooms open from arenas or corridors (LevelGenerationRules A6); bonus elevators from arenas. */
	bool IsHostOf(const FLevelBlock& DeadEnd, const FLevelBlock& Host)
	{
		return Host.IsArena() || (DeadEnd.Kind == ELevelRoomKind::RewardRoom && Host.Kind == ELevelRoomKind::Corridor);
	}

	const FLevelArenaPuzzle* FindPuzzle(const FLevelRoomLayout& Layout, const FLevelRewardSpot& Reward)
	{
		const int32 Index = UE_PTRDIFF_TO_INT32(&Reward - Layout.Rewards.GetData());
		return Layout.Puzzles.FindByPredicate([Index](const FLevelArenaPuzzle& Puzzle) { return Puzzle.Reward == Index; });
	}

	/** Above the base by its puzzle (ArenaPuzzles R10); an elevator counts its boss below. */
	int32 ExpectedStep(const FLevelRoomLayout& Layout, const FLevelRewardSpot& Reward)
	{
		const FLevelArenaPuzzle* Puzzle = FindPuzzle(Layout, Reward);
		const FArenaPuzzleEfforts Extra = LevelParamsTest::Efforts();
		return Puzzle ? ArenaPuzzles::GetEffort(Puzzle->Spec, Extra) + (Reward.Kind == ELevelRewardKind::Elevator ? Extra.Boss : 0) : -1;
	}

	/** One base reward inside every arena but the boss's (BossArena R2), upgraded rewards on other arena cells. */
	void CheckArenaRewards(FAutomationTestBase& Test, const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FCounts& Counts)
	{
		const int32 Seed = Layout.Seed;
		for (int32 Id = 0; Id < Layout.Blocks.Num(); ++Id)
		{
			const FLevelBlock& Arena = Layout.Blocks[Id];
			if (!Arena.IsArena() || Id == Layout.BossArena)
			{
				continue;
			}
			const int32 Quality = BaseQuality(Params, Arena);
			TArray<const FLevelRewardSpot*> Base, Upgraded;
			for (const FLevelRewardSpot& Reward : Layout.Rewards)
			{
				if (Reward.Block == Id && Reward.Kind == ELevelRewardKind::Base) { Base.Add(&Reward); }
				if (Reward.Block == Id && Reward.Kind == ELevelRewardKind::Upgraded) { Upgraded.Add(&Reward); }
			}
			if (Test.TestEqual(FString::Printf(TEXT("Seed %d: arena %d has one base reward"), Seed, Id), Base.Num(), 1))
			{
				Test.TestEqual(FString::Printf(TEXT("Seed %d: base reward inside the arena"), Seed), Layout.GetBlockAt(Base[0]->Cell), Id);
				Test.TestEqual(FString::Printf(TEXT("Seed %d: base quality by arena size"), Seed), Base[0]->Quality, Quality);
			}
			for (const FLevelRewardSpot* Reward : Upgraded)
			{
				++Counts.Upgraded;
				Test.TestEqual(FString::Printf(TEXT("Seed %d: upgraded reward inside the arena"), Seed), Layout.GetBlockAt(Reward->Cell), Id);
				Test.TestTrue(FString::Printf(TEXT("Seed %d: upgraded reward on its own cell"), Seed), Base.IsEmpty() || Reward->Cell != Base[0]->Cell);
				Test.TestEqual(FString::Printf(TEXT("Seed %d: upgraded by its puzzle"), Seed), Reward->Quality - Quality, ExpectedStep(Layout, *Reward));
			}
		}
	}

	/** Reward rooms (one cell) and bonus elevators (shafts, LevelGenerationRules A3a): one special door to their arena,
	    a reward inside (an elevator's at its door's layer). */
	void CheckDeadEnds(FAutomationTestBase& Test, const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FCounts& Counts)
	{
		const int32 Seed = Layout.Seed;
		for (int32 Id = 0; Id < Layout.Blocks.Num(); ++Id)
		{
			const FLevelBlock& Block = Layout.Blocks[Id];
			if (!Block.IsArenaDeadEnd())
			{
				continue;
			}
			const bool bRewardRoom = Block.Kind == ELevelRoomKind::RewardRoom;
			(bRewardRoom ? Counts.RewardRoom : Counts.Elevator) += 1;
			Test.TestEqual(FString::Printf(TEXT("Seed %d: dead end of one cell or a shaft"), Seed), Block.Cells.Num(), bRewardRoom ? 1 : Layout.Space.LayerCount);
			if (!Test.TestTrue(FString::Printf(TEXT("Seed %d: owned by its host"), Seed), Layout.Blocks.IsValidIndex(Block.Owner)
				&& IsHostOf(Block, Layout.Blocks[Block.Owner])))
			{
				continue;
			}
			const TArray<int32> Doors = Layout.GetDoorsOf(Id);
			if (Test.TestEqual(FString::Printf(TEXT("Seed %d: dead end with one door"), Seed), Doors.Num(), 1))
			{
				const FLevelDoor& Door = Layout.Doors[Doors[0]];
				Test.TestEqual(FString::Printf(TEXT("Seed %d: door to its host"), Seed), Door.GetOtherBlock(Id), Block.Owner);
				Test.TestEqual(FString::Printf(TEXT("Seed %d: special door"), Seed), Door.State, bRewardRoom ? ELevelDoorState::RewardRoomWall : ELevelDoorState::Elevator);
			}
			const FLevelCell Inside = Layout.GetElevatorCell(Id);
			const FLevelRewardSpot* Reward = Layout.Rewards.FindByPredicate([&Inside](const FLevelRewardSpot& Spot) { return Spot.Cell == Inside; });
			if (Test.TestNotNull(FString::Printf(TEXT("Seed %d: reward inside the dead end"), Seed), Reward))
			{
				const int32 Step = Reward->Quality - BaseQuality(Params, Layout.Blocks[Block.Owner]);
				Test.TestEqual(FString::Printf(TEXT("Seed %d: dead end reward quality by its puzzle"), Seed), Step, ExpectedStep(Layout, *Reward));
			}
		}
	}

	void CheckElevators(FAutomationTestBase& Test, const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FCounts& Counts)
	{
		const int32 Seed = Layout.Seed;
		for (const FLevelBonusElevator& Elevator : Layout.BonusElevators)
		{
			const FLevelRewardSpot* Reward = Layout.Rewards.FindByPredicate(
				[&](const FLevelRewardSpot& Spot) { return Spot.Kind == ELevelRewardKind::Elevator && Layout.GetBlockAt(Spot.Cell) == Elevator.Block; });
			const FLevelArenaPuzzle* Puzzle = Reward ? FindPuzzle(Layout, *Reward) : nullptr;
			if (!Test.TestNotNull(FString::Printf(TEXT("Seed %d: elevator with a puzzle"), Seed), Puzzle))
			{
				continue;
			}
			Test.TestEqual(FString::Printf(TEXT("Seed %d: elevator quality = its reward's"), Seed), Elevator.Quality, Reward->Quality);
			Counts.ExtraWaves += Puzzle->Spec.FollowUp == EArenaPuzzleFollowUp::Wave ? 1 : 0;
			const TArray<FLevelMechanismSpot> Mechanisms = Layout.Mechanisms.FilterByPredicate(
				[&Elevator](const FLevelMechanismSpot& Spot) { return Spot.Elevator == Elevator.Block; });
			const bool bMechanisms = Puzzle->Spec.Kind == EArenaPuzzleKind::PowerMechanisms;
			Test.TestEqual(FString::Printf(TEXT("Seed %d: mechanisms only for a PowerMechanisms puzzle"), Seed),
				Mechanisms.Num(), bMechanisms ? Puzzle->Spec.TriggerCount : 0);
			for (const FLevelMechanismSpot& Mechanism : Mechanisms)
			{
				Test.TestEqual(FString::Printf(TEXT("Seed %d: elevator mechanism in its arena"), Seed), Layout.GetBlockAt(Mechanism.Cell), Elevator.Arena);
			}
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsArenaRewardsTest, "TypicalShooter.LevelRooms.ArenaRewards", LevelRoomsTest::Flags)
bool FLevelRoomsArenaRewardsTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsRewardsTest;
	const FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	FCounts Counts;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRoomsTest::BuildWithDoors(Seed, Params, Layout))
		{
			continue;
		}
		CheckArenaRewards(*this, Layout, Params, Counts);
		CheckDeadEnds(*this, Layout, Params, Counts);
		CheckElevators(*this, Layout, Params, Counts);
		for (const int32 Arena : Layout.BigArenas)
		{
			TestFalse(FString::Printf(TEXT("Seed %d: reward rooms / elevators open no way around (R16)"), Seed),
				LevelRoomsTest::Reaches(Layout, Layout.MainExit, LevelRoomGraph::IsFreePassage, Arena));
		}
	}
	AddInfo(FString::Printf(TEXT("Bonuses: %d upgraded, %d reward rooms, %d elevators (%d with an extra wave)"),
		Counts.Upgraded, Counts.RewardRoom, Counts.Elevator, Counts.ExtraWaves));
	TestTrue(TEXT("Every bonus kind appears"), Counts.Upgraded > 0 && Counts.RewardRoom > 0 && Counts.Elevator > 0);

	FLevelRoomsParams Always = Params;
	Always.BigArenaBonuses = FLevelArenaBonusChances(1.f);
	Always.SmallArenaBonuses = FLevelArenaBonusChances(1.f);
	Always.RewardRoomCount = {8, 8};
	Always.SideRewardRoomShare = 0.f; // reward rooms at arenas first
	Always.BonusElevatorCount = {8, 8};
	FLevelRoomsParams Never = Params;
	Never.BigArenaBonuses = FLevelArenaBonusChances(0.f);
	Never.SmallArenaBonuses = FLevelArenaBonusChances(0.f);
	Never.RewardRoomCount = {0, 0};
	Never.BonusElevatorCount = {0, 0};
	FLevelRoomLayout Layout;
	if (TestTrue(TEXT("Plan with every bonus fits"), LevelRoomsTest::BuildWithDoors(1, Always, Layout) || LevelRoomsTest::BuildWithDoors(2, Always, Layout)))
	{
		const int32 Arenas = Layout.Blocks.FilterByPredicate([](const FLevelBlock& Block) { return Block.IsArena() && Block.Kind != ELevelRoomKind::BossArena; }).Num();
		TestEqual(TEXT("Chance 1: every arena but the boss's has an upgraded reward"),
			Layout.Rewards.FilterByPredicate([](const FLevelRewardSpot& Spot) { return Spot.Kind == ELevelRewardKind::Upgraded; }).Num(), Arenas);
		TestTrue(TEXT("Chance 1: reward rooms and elevators"), LevelRoomsTest::CountKind(Layout, ELevelRoomKind::RewardRoom) > 0 && !Layout.BonusElevators.IsEmpty());
	}
	if (TestTrue(TEXT("Plan without bonuses fits"), LevelRoomsTest::BuildWithDoors(1, Never, Layout) || LevelRoomsTest::BuildWithDoors(2, Never, Layout)))
	{
		TestTrue(TEXT("Chance 0: only base rewards and the boss's"), Layout.Rewards.FilterByPredicate(
			[](const FLevelRewardSpot& Spot) { return Spot.Kind != ELevelRewardKind::Base && Spot.Kind != ELevelRewardKind::Boss; }).IsEmpty());
		TestTrue(TEXT("Chance 0: no dead ends"), !Layout.Blocks.ContainsByPredicate([](const FLevelBlock& Block) { return Block.IsArenaDeadEnd(); }));
	}
	return true;
}

#endif
