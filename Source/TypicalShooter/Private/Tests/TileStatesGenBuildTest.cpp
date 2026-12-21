// Tests for building the level made harder (TileStates R27-R31, R34): mechanisms with and without their element, puzzles that
// power them, the kind of power from the set; no slot - no complication.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "LevelTileTestActors.h"
#include "PuzzleSlotsTestDecor.h"
#include "RunBuildTestFixture.h"
#include "LevelGen/GreyBox/LevelGreyChamferNiche.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelBonusElevator.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "LevelGen/Tiles/LevelTilePointComponents.h"

namespace TileStatesGenBuildTest
{
	constexpr int32 Seeds = 8;

	ALevelRoomsBuilder* Build(UWorld& World, const ULevelBiome& Biome, const int32 Seed)
	{
		ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Biome = &Biome;
		Builder->Seed = Seed;
		FLevelRoomsParams& Rooms = Builder->Rooms;
		Rooms.BypassCount = 2;
		Rooms.BigArenaBonuses = Rooms.SmallArenaBonuses = FLevelArenaBonusChances(1.f);
		Rooms.Power.MainRouteShare = Rooms.Power.BypassMechanismShare = Rooms.Power.RewardMechanismShare = 0.5f;
		Rooms.Power.EmptyShare = Rooms.Power.UnpoweredShare = 0.5f;
		Rooms.Power.BranchShare = 1.f;
		Builder->FinishSpawning(FTransform::Identity);
		return Builder;
	}

	/** Corridors and arenas with slots for triggers. */
	ULevelBiome* MakeSlotBiome()
	{
		ULevelBiome* Biome = RunBuildTest::MakeBiome();
		PuzzleSlotsTestDecor::AddSlotDecor(*Biome);
		LevelBiomeTest::AddTiles(*Biome, {LevelBiomeTest::MakeTile(ELevelTileRole::Chamfer, ALevelGreyChamferNiche::StaticClass(), 100.f)});
		return Biome;
	}

	bool HasSource(const ULevelStateComponent* Target, const ULevelStateComponent* Source)
	{
		return Target && Source && Target->GetSources().Contains(Source);
	}

	const ALevelBonusElevator* FindElevator(const ALevelRoomsBuilder& Builder, const int32 Block)
	{
		const FLevelCell Cell = Builder.GetLayout().GetElevatorCell(Block);
		const TObjectPtr<ALevelBonusElevator>* Found = Builder.GetBonusElevators().FindByPredicate([&Cell](const ALevelBonusElevator* Item) { return Item->Cell == Cell; });
		return Found ? Found->Get() : nullptr;
	}

	const ULevelStateComponent* FindCleared(const ALevelRoomsBuilder& Builder, const int32 Block)
	{
		const TObjectPtr<ALevelArena>* Found = Builder.GetArenas().FindByPredicate([&](const ALevelArena* Arena) { return Arena->Cells == Builder.GetLayout().Blocks[Block].Cells; });
		return Found ? (*Found)->GetClearedPower() : nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesGenBuildSourcesTest, "TypicalShooter.TileStates.Gen.Build.Sources", RunBuildTest::Flags)
bool FTileStatesGenBuildSourcesTest::RunTest(const FString& Parameters)
{
	using namespace TileStatesGenBuildTest;
	const ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = MakeSlotBiome();
	for (const ULevelRoomStyle* Style : LevelBiomeTest::GetStyles(*Biome))
	{
		// Souls and batteries, by the set's weights (R34).
		ULevelSlotObject* Battery = LevelBiomeTest::MakeSlotObject(ELevelSlotKind::Mechanism, ALevelTileTestMechanism::StaticClass());
		const_cast<ULevelTileSet*>(Style->TileSet.Get())->SlotObjects.Add({Battery, 1.f});
	}
	int32 Full = 0, Empty = 0, Unpowered = 0, Route = 0, Souls = 0, Batteries = 0, Elevators = 0, BypassPuzzles = 0, Rooms = 0;
	for (int32 Seed = 1; Seed <= Seeds; ++Seed)
	{
		ALevelRoomsBuilder* Builder = Build(*Fixture.World, *Biome, Seed);
		const FLevelRoomLayout& Layout = Builder->GetLayout();
		for (int32 Index = 0; Index < Layout.Mechanisms.Num(); ++Index)
		{
			const FLevelMechanismSpot& Spot = Layout.Mechanisms[Index];
			const ALevelMechanism* Mechanism = Builder->GetMechanisms()[Index];
			const FString What = FString::Printf(TEXT("Seed %d mechanism %d: "), Seed, Index);
			if (Spot.Puzzle != INDEX_NONE || !TestNotNull(What + TEXT("stands there"), Mechanism))
			{
				continue;
			}
			(Mechanism->Resource == EPowerSourceRefill::Soul ? Souls : Batteries) += 1;
			(Spot.bHolds ? Full : Empty) += 1;
			TestEqual(What + TEXT("its element is inside as planned"), Mechanism->IsPowering(), Spot.bHolds);
			const bool bPuzzle = Spot.PoweredBy != INDEX_NONE;
			Unpowered += bPuzzle ? 1 : 0;
			TestEqual(What + TEXT("awaits its puzzle or is ready"), Mechanism->GetStates()->GetState(), bPuzzle ? ETileState::AwaitingPower : ETileState::Ready);
			TestTrue(What + TEXT("the puzzle is its source"), !bPuzzle || (Builder->GetPuzzles()[Spot.PoweredBy]
				&& HasSource(Mechanism->GetStates(), Builder->GetPuzzles()[Spot.PoweredBy]->GetStates())));
			if (Spot.Elevator != INDEX_NONE)
			{
				++Elevators;
				const ALevelBonusElevator* Elevator = FindElevator(*Builder, Spot.Elevator);
				TestTrue(What + TEXT("calls its elevator"), Elevator && HasSource(Elevator->GetStates(), Mechanism->GetStates()));
				const ULevelStateComponent* Cleared = FindCleared(*Builder, Layout.GetBlockAt(Spot.Cell));
				TestTrue(What + TEXT("... but not before the arena is cleared"), Elevator && HasSource(Elevator->GetStates(), Cleared) && !Elevator->GetStates()->CanUse());
				continue;
			}
			const ALevelDoor* Door = Builder->GetDoors()[Spot.Door];
			TestTrue(What + TEXT("powers its door"), Door && HasSource(Door->GetStates(), Mechanism->GetStates()));
			TestEqual(What + TEXT("the door works with the element inside"), Door && Door->GetStates()->CanUse(), Spot.bHolds);
			Route += Layout.Doors[Spot.Door].bHeldOpen ? 1 : 0;
			Rooms += Layout.Doors[Spot.Door].State == ELevelDoorState::RewardRoomWall ? 1 : 0;
		}
		for (int32 Index = 0; Index < Layout.Puzzles.Num(); ++Index)
		{
			const int32 Door = Layout.Puzzles[Index].Door;
			if (Door != INDEX_NONE && TestNotNull(TEXT("A bypass's puzzle"), Builder->GetPuzzles()[Index].Get()))
			{
				++BypassPuzzles;
				TestTrue(TEXT("... opens the bypass"), HasSource(Builder->GetDoors()[Door]->GetStates(), Builder->GetPuzzles()[Index]->GetStates()));
			}
		}
		TestTrue(TEXT("The main route stays free"), LevelRoomsTest::Reaches(Layout, Layout.MainExit, LevelRoomGraph::IsFreePassage));
		Builder->Destroy();
	}
	AddInfo(FString::Printf(TEXT("full %d, empty %d, unpowered %d, route %d, souls %d, batteries %d, elevators %d, bypass puzzles %d, reward rooms %d"),
		Full, Empty, Unpowered, Route, Souls, Batteries, Elevators, BypassPuzzles, Rooms));
	TestTrue(TEXT("Full, empty and unpowered mechanisms"), Full > 0 && Empty > 0 && Unpowered > 0);
	TestTrue(TEXT("On the route, at elevators, reward rooms; puzzles at bypasses"), Route > 0 && Elevators > 0 && Rooms > 0 && BypassPuzzles > 0);
	TestTrue(TEXT("Both kinds of power"), Souls > 0 && Batteries > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesGenBuildNoSlotsTest, "TypicalShooter.TileStates.Gen.Build.NoSlots", RunBuildTest::Flags)
bool FTileStatesGenBuildNoSlotsTest::RunTest(const FString& Parameters)
{
	using namespace TileStatesGenBuildTest;
	const ShootingTest::FWorldFixture Fixture(true);
	const ULevelBiome* Biome = RunBuildTest::MakeBiome();
	for (const ULevelRoomStyle* Style : LevelBiomeTest::GetStyles(*Biome))
	{
		LevelBiomeTest::ReplaceTile(*Style, ELevelTileRole::Door, ALevelTileTestBareDoor::StaticClass());
	}
	int32 Bypasses = 0, Rooms = 0, Elevators = 0, Upgraded = 0;
	for (int32 Seed = 1; Seed <= Seeds; ++Seed)
	{
		ALevelRoomsBuilder* Builder = Build(*Fixture.World, *Biome, Seed);
		const FLevelRoomLayout& Layout = Builder->GetLayout();
		const FString What = FString::Printf(TEXT("Seed %d: "), Seed);
		TestTrue(What + TEXT("no mechanisms"), Layout.Mechanisms.IsEmpty());
		for (int32 Index = 0; Index < Layout.Doors.Num(); ++Index)
		{
			if (Layout.Doors[Index].bBypass)
			{
				++Bypasses;
				TestTrue(What + TEXT("a bypass works as it was"), Layout.Doors[Index].State == ELevelDoorState::Unlocked && Builder->GetDoors()[Index]->GetStates()->CanUse());
			}
		}
		for (int32 Index = 0; Index < Layout.Rewards.Num(); ++Index)
		{
			const FLevelRewardSpot& Reward = Layout.Rewards[Index];
			const int32 Room = Layout.GetBlockAt(Reward.Cell);
			if (Reward.Kind == ELevelRewardKind::RewardRoom)
			{
				++Rooms;
				TestTrue(What + TEXT("a reward room's wall is shot through"), Builder->GetDoors()[Layout.FindDoor(Room, Reward.Block)]->IsDestructible());
			}
			else if (Reward.Kind == ELevelRewardKind::Elevator)
			{
				++Elevators;
				const ALevelBonusElevator* Elevator = FindElevator(*Builder, Room);
				TestTrue(What + TEXT("an elevator comes once the arena is cleared"), Elevator && Elevator->GetStates()->GetSources().Num() == 1
					&& HasSource(Elevator->GetStates(), FindCleared(*Builder, Reward.Block)));
			}
			else if (Reward.Kind == ELevelRewardKind::Upgraded)
			{
				++Upgraded;
				ULevelRewardPointComponent* Point = Builder->GetRewardPoint(Index);
				TestTrue(What + TEXT("an upgraded reward too"), Point && HasSource(&Point->GetStates(), FindCleared(*Builder, Reward.Block)));
				TestEqual(What + TEXT("... no rarer than the base one"), Reward.Quality, Layout.Rewards.FindByPredicate([&Reward](const FLevelRewardSpot& Spot)
				{
					return Spot.Block == Reward.Block && Spot.Kind == ELevelRewardKind::Base;
				})->Quality);
			}
		}
		Builder->Destroy();
	}
	TestTrue(TEXT("Every kind of branch seen"), Bypasses > 0 && Rooms > 0 && Elevators > 0 && Upgraded > 0);
	return true;
}

#endif
