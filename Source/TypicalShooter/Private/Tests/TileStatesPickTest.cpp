// Tests for picking tiles by the states their place needs (TileStates R13).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "RunBuildTestFixture.h"
#include "ShootingTestFixture.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "LevelGen/States/TileStateNeeds.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "LevelGen/Tiles/LevelTiles.h"
#include "TileStatesTestActors.h"

namespace TileStatesPickTest
{
	bool HasError(const TArray<FLevelTileIssue>& Issues, const TCHAR* What)
	{
		return Issues.ContainsByPredicate([What](const FLevelTileIssue& Issue)
		{
			return Issue.Severity == ELevelTileIssueSeverity::Error && Issue.Message.Contains(What) && Issue.Message.Contains(TEXT("Sealed"));
		});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesPickTest, "TypicalShooter.TileStates.Pick.ByStates", ShootingTest::Flags)
bool FTileStatesPickTest::RunTest(const FString& Parameters)
{
	using namespace LevelBiomeTest;
	ULevelTileSet* Set = NewObject<ULevelTileSet>();
	const TSoftClassPtr<ALevelTileActor> Unsealable(ATileStatesTestUnsealableDoor::StaticClass());
	const TSoftClassPtr<ALevelTileActor> Full(ALevelDoor::StaticClass());
	Set->AddTile(ELevelTileRole::Door, Unsealable, 100.f);
	FLevelTileQuery Query;
	Query.Role = ELevelTileRole::Door;
	TestTrue(TEXT("A place that asks nothing takes any"), LevelTiles::Pick(*Set, Query, 1) == Unsealable);
	Query.States = TileStateNeeds::ForDoor(ELevelDoorState::Arena, false);
	TestTrue(TEXT("An arena's door must be sealed: none fits"), LevelTiles::Pick(*Set, Query, 1).IsNull());
	Set->AddTile(ELevelTileRole::Door, Full, 0.1f);
	for (int32 Seed = 0; Seed < 20; ++Seed)
	{
		TestTrue(TEXT("Only the fitting one, however rare"), LevelTiles::Pick(*Set, Query, Seed) == Full);
	}
	Query.States = TileStateNeeds::ForDoor(ELevelDoorState::Mechanism, false);
	TestTrue(TEXT("Both can await power: by weight"), LevelTiles::Pick(*Set, Query, 1) == Unsealable);
	Query.States = TileStateNeeds::ForDoor(ELevelDoorState::Mechanism, true);
	TestTrue(TEXT("With a fight beside it: the full one"), LevelTiles::Pick(*Set, Query, 1) == Full);

	Set->AddSlotObject(MakeSlotObject(ELevelSlotKind::Mechanism, ATileStatesTestUnsealableMechanism::StaticClass()));
	const int32 Needs = TileStateNeeds::ForSlotObject(ELevelSlotKind::Mechanism);
	TestTrue(TEXT("Slot objects too: none fits"), LevelSlotObjects::HasObject(*Set, ELevelSlotKind::Mechanism) && !LevelSlotObjects::HasObject(*Set, ELevelSlotKind::Mechanism, Needs));
	const ULevelSlotObject* Mechanism = MakeSlotObject(ELevelSlotKind::Mechanism);
	Set->AddSlotObject(Mechanism, 0.1f);
	TestTrue(TEXT("The fitting one"), LevelSlotObjects::Pick(*Set, ELevelSlotKind::Mechanism, 3, Needs) == Mechanism);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesPickStyleTest, "TypicalShooter.TileStates.Pick.Style", ShootingTest::Flags)
bool FTileStatesPickStyleTest::RunTest(const FString& Parameters)
{
	using namespace TileStatesPickTest;
	const ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = RunBuildTest::MakeBiome();
	const ULevelArenaStyle& Style = LevelBiomeTest::GetArenaStyle(*Biome);
	TestFalse(TEXT("The full doors are fine"), HasError(LevelTileValidation::CheckStyle(Style), TEXT("Door tile")));
	LevelBiomeTest::ReplaceTile(Style, ELevelTileRole::Door, ATileStatesTestUnsealableDoor::StaticClass());
	TestTrue(TEXT("No door can be sealed: the style's error"), HasError(LevelTileValidation::CheckStyle(Style), TEXT("Door tile")));
	TestFalse(TEXT("The mechanisms are fine"), HasError(LevelTileValidation::CheckStyle(Style), TEXT("Mechanism slot object")));
	LevelBiomeTest::ReplaceSlotObject(Style, ELevelSlotKind::Mechanism, ATileStatesTestUnsealableMechanism::StaticClass());
	TestTrue(TEXT("No mechanism can be sealed: an error too"), HasError(LevelTileValidation::CheckStyle(Style), TEXT("Mechanism slot object")));

	LevelBiomeTest::ReplaceTile(LevelBiomeTest::GetBossArenaStyle(*Biome), ELevelTileRole::Door, ATileStatesTestUnsealableDoor::StaticClass());
	const ALevelRoomsBuilder* Builder = RunBuildTest::SpawnBuilder(*Fixture.World, nullptr, Biome, 7);
	const FLevelRoomLayout& Layout = Builder->GetLayout();
	int32 Left = 0;
	for (int32 Index = 0; Index < Layout.Doors.Num(); ++Index)
	{
		const FLevelDoor& Door = Layout.Doors[Index];
		const bool bArena = Door.State == ELevelDoorState::Arena && !LevelCells::IsVertical(Door.Dir);
		Left += bArena ? 1 : 0;
		TestTrue(TEXT("Such a door is left out of its place"), !bArena || !Builder->GetDoors()[Index]);
	}
	TestTrue(TEXT("Arena doors seen"), Left > 0);
	return true;
}

#endif
