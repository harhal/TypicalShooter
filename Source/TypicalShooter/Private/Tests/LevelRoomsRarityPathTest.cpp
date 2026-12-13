// Reward rarity = base + the steps on the easiest way from the entrance (LevelGenerationRules B10): puzzles on the way and
// its own, mechanisms (soul 3 / battery 2), walls to shoot through (1).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Rooms/LevelRewardRarity.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzle.h"
#include "PowerGrid/PowerGridFragment.h"

namespace LevelRoomsRarityPathTest
{
	void Link(FLevelRoomLayout& Layout, const int32 A, const int32 B, const ELevelDoorState State)
	{
		FLevelDoor& Door = Layout.Doors.AddDefaulted_GetRef();
		Door.Cell = Layout.Blocks[A].Cells[0];
		Door.BlockA = A;
		Door.BlockB = B;
		Door.State = State;
	}

	void AddPuzzle(FLevelRoomLayout& Layout, const int32 Block, const int32 Reward, const EArenaPuzzleKind Kind, const int32 Count,
		const EArenaPuzzleFollowUp FollowUp = EArenaPuzzleFollowUp::None)
	{
		FLevelArenaPuzzle& Puzzle = Layout.Puzzles.AddDefaulted_GetRef();
		Puzzle.Block = Block;
		Puzzle.Reward = Reward;
		Puzzle.Spec.Kind = Kind;
		Puzzle.Spec.TriggerCount = Count;
		Puzzle.Spec.FollowUp = FollowUp;
	}

	/**
	 * Entrance 0 - corridor 1 - big arena 2 (reward room 3 behind a timed puzzle with a wave) -mechanism- corridor 4 (reward
	 * room 7 without slots: a wall to shoot through) - small arena 5 (upgraded reward, bonus elevator 8 with a mechanism);
	 * corridor 6 joins 1 and 4 through a broken door (Bypass opens it).
	 */
	FLevelRoomLayout MakeLayout(const bool bBypass)
	{
		FLevelRoomLayout Layout;
		const ELevelRoomKind Kinds[] = {ELevelRoomKind::Entrance, ELevelRoomKind::Corridor, ELevelRoomKind::BigArena, ELevelRoomKind::Secret,
			ELevelRoomKind::Corridor, ELevelRoomKind::SmallArena, ELevelRoomKind::Corridor, ELevelRoomKind::Secret, ELevelRoomKind::BonusElevator};
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Kinds); ++Index)
		{
			Layout.AddBlock(Kinds[Index], {FLevelCell(Index, 0, 0)}, 0);
		}
		Layout.Entrance = 0;
		Link(Layout, 0, 1, ELevelDoorState::Open);
		Link(Layout, 1, 2, ELevelDoorState::Arena);
		Link(Layout, 2, 3, ELevelDoorState::Secret);
		Link(Layout, 2, 4, ELevelDoorState::Mechanism);
		Link(Layout, 4, 5, ELevelDoorState::Arena);
		Link(Layout, 1, 6, ELevelDoorState::Open);
		Link(Layout, 6, 4, bBypass ? ELevelDoorState::Open : ELevelDoorState::Broken);
		Link(Layout, 4, 7, ELevelDoorState::Secret);
		Link(Layout, 5, 8, ELevelDoorState::Elevator);
		auto Cell = [](const int32 Block) { return FLevelCell(Block, 0, 0); };
		Layout.Rewards = {{Cell(2), 2, ELevelRewardKind::Base}, {Cell(3), 2, ELevelRewardKind::Secret}, {Cell(5), 5, ELevelRewardKind::Base},
			{Cell(5), 5, ELevelRewardKind::Upgraded}, {Cell(7), 4, ELevelRewardKind::Secret}, {Cell(8), 5, ELevelRewardKind::Elevator}};
		AddPuzzle(Layout, 2, 1, EArenaPuzzleKind::PressAllButtonsTimed, 3, EArenaPuzzleFollowUp::Wave);
		AddPuzzle(Layout, 5, 3, EArenaPuzzleKind::HitTarget, 1);
		AddPuzzle(Layout, 4, 4, EArenaPuzzleKind::HitTarget, 0);
		AddPuzzle(Layout, 5, 5, EArenaPuzzleKind::PressButton, 1);
		Layout.BonusElevators.Add({8, 5, 0});
		FLevelMechanismSpot& Mechanism = Layout.Mechanisms.AddDefaulted_GetRef();
		Mechanism.Elevator = 0;
		FLevelMechanismSpot& DoorMechanism = Layout.Mechanisms.AddDefaulted_GetRef();
		DoorMechanism.Door = 3;
		return Layout;
	}

	TArray<int32> GetQualities(const FLevelRoomLayout& Layout)
	{
		TArray<int32> Result;
		for (const FLevelRewardSpot& Reward : Layout.Rewards)
		{
			Result.Add(Reward.Quality);
		}
		return Result;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsRarityPathTest, "TypicalShooter.LevelRooms.RarityPath.Steps",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelRoomsRarityPathTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsRarityPathTest;
	FLevelRoomsParams Params;
	Params.BigArenaQuality = 0;
	Params.SmallArenaQuality = 1;
	TestEqual(TEXT("Default steps: soul 3"), Params.RaritySteps.SoulMechanism, 3);
	TestEqual(TEXT("Default steps: battery 2"), Params.RaritySteps.BatteryMechanism, 2);
	TestEqual(TEXT("Default steps: wall 1"), Params.RaritySteps.DestructibleWall, 1);
	const int32 TimedWave = ArenaPuzzles::GetRewardStep(EArenaPuzzleKind::PressAllButtonsTimed, EArenaPuzzleFollowUp::Wave);
	const int32 Target = ArenaPuzzles::GetRewardStep(EArenaPuzzleKind::HitTarget, EArenaPuzzleFollowUp::None);
	const int32 ButtonBoss = ArenaPuzzles::GetRewardStep(EArenaPuzzleKind::PressButton, EArenaPuzzleFollowUp::Boss);

	FLevelRoomLayout Layout = MakeLayout(false);
	LevelRewardRarity::Apply(Layout, Params, EPowerSourceRefill::Soul);
	TestEqual(TEXT("Soul mechanism on the way"), GetQualities(Layout), TArray<int32>{
		0,                         // big arena's base: nothing on the way
		TimedWave,                 // reward room: its puzzle with the wave
		1 + 3,                     // small arena behind the soul mechanism
		1 + 3 + Target,            // its upgraded reward: + own puzzle
		0 + 3 + 1,                 // side reward room off the corridor: mechanism + wall to shoot through
		1 + 3 + ButtonBoss + 3,    // bonus elevator: arena + own puzzle with the boss + its soul mechanism
	});
	TestEqual(TEXT("The bonus elevator takes its reward's rarity"), Layout.BonusElevators[0].Quality, Layout.Rewards[5].Quality);

	Layout = MakeLayout(false);
	LevelRewardRarity::Apply(Layout, Params, EPowerSourceRefill::Battery);
	TestEqual(TEXT("Battery mechanism: step 2"), Layout.Rewards[2].Quality, 1 + 2);

	Layout = MakeLayout(true);
	LevelRewardRarity::Apply(Layout, Params, EPowerSourceRefill::Soul);
	TestEqual(TEXT("The easiest way goes around the mechanism"), Layout.Rewards[2].Quality, 1);
	TestEqual(TEXT("The side room too"), Layout.Rewards[4].Quality, 1);
	TestEqual(TEXT("Behind a reward room wall: its puzzle step"), LevelRewardRarity::FindEasiestSteps(Layout, Params, EPowerSourceRefill::Soul).FindRef(3), TimedWave);
	return true;
}

#endif
