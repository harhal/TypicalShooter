// Tests for arena rewards and bonuses (LevelRooms R10, R11, R16).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"

namespace LevelRoomsRewardsTest
{
	struct FCounts
	{
		int32 Upgraded = 0;
		int32 Secret = 0;
		int32 Elevator = 0;
		int32 ExtraWaves = 0;
	};

	int32 BaseQuality(const FLevelRoomsParams& Params, const FLevelBlock& Arena)
	{
		return Arena.Kind == ELevelRoomKind::BigArena ? Params.BigArenaQuality : Params.SmallArenaQuality;
	}

	/** One base reward inside every arena, upgraded rewards on other arena cells. */
	void CheckArenaRewards(FAutomationTestBase& Test, const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FCounts& Counts)
	{
		const int32 Seed = Layout.Seed;
		for (int32 Id = 0; Id < Layout.Blocks.Num(); ++Id)
		{
			const FLevelBlock& Arena = Layout.Blocks[Id];
			if (!Arena.IsArena())
			{
				continue;
			}
			const int32 Quality = BaseQuality(Params, Arena);
			TArray<const FLevelRewardSpot*> Base, Upgraded;
			for (const FLevelRewardSpot& Reward : Layout.Rewards)
			{
				if (Reward.Arena == Id && Reward.Kind == ELevelRewardKind::Base) { Base.Add(&Reward); }
				if (Reward.Arena == Id && Reward.Kind == ELevelRewardKind::Upgraded) { Upgraded.Add(&Reward); }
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
				Test.TestTrue(FString::Printf(TEXT("Seed %d: upgraded by 1-2"), Seed), Params.BonusQualityStep.Contains(Reward->Quality - Quality));
			}
		}
	}

	/** Secret rooms and bonus elevators: one cell, one special door to their arena, a reward inside. */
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
			const bool bSecret = Block.Kind == ELevelRoomKind::Secret;
			(bSecret ? Counts.Secret : Counts.Elevator) += 1;
			Test.TestEqual(FString::Printf(TEXT("Seed %d: dead end of one cell"), Seed), Block.Cells.Num(), 1);
			Test.TestTrue(FString::Printf(TEXT("Seed %d: owned by an arena"), Seed), Layout.Blocks.IsValidIndex(Block.Owner) && Layout.Blocks[Block.Owner].IsArena());
			const TArray<int32> Doors = Layout.GetDoorsOf(Id);
			if (Test.TestEqual(FString::Printf(TEXT("Seed %d: dead end with one door"), Seed), Doors.Num(), 1))
			{
				const FLevelDoor& Door = Layout.Doors[Doors[0]];
				Test.TestEqual(FString::Printf(TEXT("Seed %d: door to its arena"), Seed), Door.GetOtherBlock(Id), Block.Owner);
				Test.TestEqual(FString::Printf(TEXT("Seed %d: special door"), Seed), Door.State, bSecret ? ELevelDoorState::Secret : ELevelDoorState::Elevator);
			}
			const FLevelRewardSpot* Reward = Layout.Rewards.FindByPredicate([&Block](const FLevelRewardSpot& Spot) { return Spot.Cell == Block.Cells[0]; });
			if (Test.TestNotNull(FString::Printf(TEXT("Seed %d: reward inside the dead end"), Seed), Reward))
			{
				const int32 Step = Reward->Quality - BaseQuality(Params, Layout.Blocks[Block.Owner]);
				Test.TestTrue(FString::Printf(TEXT("Seed %d: dead end reward quality"), Seed),
					(bSecret ? Params.BonusQualityStep : Params.ElevatorQualityStep).Contains(Step));
			}
		}
	}

	void CheckElevators(FAutomationTestBase& Test, const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FCounts& Counts)
	{
		const int32 Seed = Layout.Seed;
		for (const FLevelBonusElevator& Elevator : Layout.BonusElevators)
		{
			Counts.ExtraWaves += Elevator.bExtraWave ? 1 : 0;
			const int32 Step = Elevator.Quality - BaseQuality(Params, Layout.Blocks[Elevator.Arena]);
			Test.TestEqual(FString::Printf(TEXT("Seed %d: extra wave from step 2"), Seed), Elevator.bExtraWave, Step >= Params.ElevatorExtraWaveStep);
			const TArray<FLevelMechanismSpot> Mechanisms = Layout.Mechanisms.FilterByPredicate(
				[&Elevator](const FLevelMechanismSpot& Spot) { return Spot.Elevator == Elevator.Block; });
			Test.TestTrue(FString::Printf(TEXT("Seed %d: 1..by-quality mechanisms"), Seed),
				Mechanisms.Num() >= 1 && Mechanisms.Num() <= Params.ElevatorMechanismsByStep[FMath::Min(Step, 2)]);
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
			TestFalse(FString::Printf(TEXT("Seed %d: secret rooms / elevators open no way around (R16)"), Seed),
				LevelRoomsTest::Reaches(Layout, Layout.MainExit, LevelRoomGraph::IsFreePassage, Arena));
		}
	}
	AddInfo(FString::Printf(TEXT("Bonuses: %d upgraded, %d secret rooms, %d elevators (%d with an extra wave)"),
		Counts.Upgraded, Counts.Secret, Counts.Elevator, Counts.ExtraWaves));
	TestTrue(TEXT("Every bonus kind appears"), Counts.Upgraded > 0 && Counts.Secret > 0 && Counts.Elevator > 0);

	FLevelRoomsParams Always = Params;
	Always.BigArenaBonuses = FLevelArenaBonusChances(1.f, 1.f, 1.f);
	Always.SmallArenaBonuses = FLevelArenaBonusChances(1.f, 1.f, 1.f);
	FLevelRoomsParams Never = Params;
	Never.BigArenaBonuses = FLevelArenaBonusChances(0.f, 0.f, 0.f);
	Never.SmallArenaBonuses = FLevelArenaBonusChances(0.f, 0.f, 0.f);
	FLevelRoomLayout Layout;
	if (TestTrue(TEXT("Plan with every bonus fits"), LevelRoomsTest::BuildWithDoors(1, Always, Layout) || LevelRoomsTest::BuildWithDoors(2, Always, Layout)))
	{
		const int32 Arenas = Layout.Blocks.FilterByPredicate([](const FLevelBlock& Block) { return Block.IsArena(); }).Num();
		TestEqual(TEXT("Chance 1: every arena has an upgraded reward"),
			Layout.Rewards.FilterByPredicate([](const FLevelRewardSpot& Spot) { return Spot.Kind == ELevelRewardKind::Upgraded; }).Num(), Arenas);
		TestTrue(TEXT("Chance 1: secret rooms and elevators"), LevelRoomsTest::CountKind(Layout, ELevelRoomKind::Secret) > 0 && !Layout.BonusElevators.IsEmpty());
	}
	if (TestTrue(TEXT("Plan without bonuses fits"), LevelRoomsTest::BuildWithDoors(1, Never, Layout) || LevelRoomsTest::BuildWithDoors(2, Never, Layout)))
	{
		TestTrue(TEXT("Chance 0: only base rewards"), Layout.Rewards.FilterByPredicate(
			[](const FLevelRewardSpot& Spot) { return Spot.Kind != ELevelRewardKind::Base; }).IsEmpty());
		TestTrue(TEXT("Chance 0: no dead ends"), !Layout.Blocks.ContainsByPredicate([](const FLevelBlock& Block) { return Block.IsArenaDeadEnd(); }));
	}
	return true;
}

#endif
