// The grey core catalogue (LevelGenerationRules B1, stage B content): every core passes its tile's validation (footprint,
// space, points, slots), shop / reward room cores carry reward points, arena cores slots.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
#include "LevelGen/GreyBox/LevelGreyCores.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Tiles/LevelCoreTile.h"
#include "LevelGen/Tiles/LevelTilePoints.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "LevelGen/Tiles/LevelTriggerSlots.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelCoresGreyCatalogueTest, "TypicalShooter.LevelCores.GreyCatalogue",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelCoresGreyCatalogueTest::RunTest(const FString& Parameters)
{
	ShootingTest::FWorldFixture Fixture;
	const FLevelRoomGeometry Geometry;
	const TArray<FLevelGreyCoreEntry> Catalogue = LevelGreyCores::GetCatalogue();
	TestEqual(TEXT("Six cores"), Catalogue.Num(), 6);
	for (const FLevelGreyCoreEntry& Entry : Catalogue)
	{
		const FString What = Entry.Name;
		ULevelCoreTile* Tile = NewObject<ULevelCoreTile>();
		Tile->Prefab = Entry.Class;
		Tile->Footprint = Entry.Footprint;
		Tile->RoomKinds = Entry.Kinds;
		Tile->bAllowsDoorCells = Entry.bAllowsDoorCells;
		for (const FLevelTileIssue& Issue : LevelTileValidation::CheckInWorld(*Fixture.World, *Tile, Geometry))
		{
			AddError(FString::Printf(TEXT("%s: %s"), *What, *Issue.Message));
		}
		const FLevelTilePoints Points = LevelTilePoints::Collect(Entry.Class);
		const bool bArena = Entry.Kinds.Contains(ELevelRoomKind::BigArena) || Entry.Kinds.Contains(ELevelRoomKind::SmallArena);
		TestTrue(What + TEXT(": reward points"), !Points.Rewards.IsEmpty());
		TestEqual(What + TEXT(": trigger slots only on arena cores"), !LevelTriggerSlots::Collect(Entry.Class).IsEmpty(), bArena);
	}
	return true;
}

#endif
