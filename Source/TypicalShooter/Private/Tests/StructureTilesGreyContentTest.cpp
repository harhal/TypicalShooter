// The grey content of the core editor feature (CoreEditor R8): the ritual core with cells of several roles, the laser props
// structure (an emitter and a catcher, no behaviour) in the corridor and arena sets; both without issues.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "CoreTestContent.h"
#include "TileTestContent.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Tiles/LevelCoreTileActor.h"
#include "LevelGen/Tiles/LevelStructureTileActor.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "ShootingTestFixture.h"

namespace StructureTilesGreyContentTest
{
	bool HasTile(const TCHAR* SetPath, const ALevelTileActor* Tile)
	{
		const ULevelTileSet* Set = LoadObject<ULevelTileSet>(nullptr, SetPath);
		const FLevelTileSetRole* Role = Set ? Set->FindRole(ELevelTileRole::Structure) : nullptr;
		return Role && Role->Entries.ContainsByPredicate([Tile](const FLevelTileSetEntry& Entry) { return Entry.LoadTile() == Tile; });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStructureTilesGreyContentTest, "TypicalShooter.StructureTiles.GreyContent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FStructureTilesGreyContentTest::RunTest(const FString& Parameters)
{
	using namespace StructureTilesGreyContentTest;
	using ERole = ELevelTileCellRole;
	const ALevelCoreTileActor* Ritual = Cast<ALevelCoreTileActor>(CoreTestContent::GetPrefab(TEXT("Ritual"))->GetDefaultObject());
	const UClass* LaserClass = LoadClass<ALevelStructureTileActor>(nullptr, TEXT("/Game/Levels/Prefabs/Common/Common/Common/BP_GreyRoom_Structure_LaserProps.BP_GreyRoom_Structure_LaserProps_C"));
	const ALevelStructureTileActor* Laser = LaserClass ? GetDefault<ALevelStructureTileActor>(LaserClass) : nullptr;
	if (!TestNotNull(TEXT("Grey ritual core"), Ritual) || !TestNotNull(TEXT("Grey laser props"), Laser))
	{
		return false;
	}
	TSet<ERole> Roles;
	for (const FLevelTileCell& Cell : Ritual->Cells)
	{
		Roles.Add(Cell.Role);
	}
	TestTrue(TEXT("The ritual core's portal cells are spawn cells, its altar solid"), Roles.Contains(ERole::SpawnPoint) && Roles.Contains(ERole::Solid));

	ShootingTest::FWorldFixture Fixture;
	TestEqual(TEXT("The laser has two parts"), Laser->Parts.Num(), 2);
	for (const FLevelStructurePart& Part : Laser->Parts)
	{
		UClass* Prefab = Part.Prefab.LoadSynchronous();
		TestTrue(TEXT("... each put together in its blueprint"), TileTestContent::IsPutTogetherInBlueprint(*Fixture.World, Prefab));
	}
	TestTrue(TEXT("... an emitter and a catcher"), Laser->Parts.Num() == 2 && Laser->Parts[0].Prefab != Laser->Parts[1].Prefab);
	TestTrue(TEXT("... facing each other"), Laser->Parts.Num() == 2 && (Laser->Parts[0].Facing + 3) % 6 == Laser->Parts[1].Facing);
	TestTrue(TEXT("The beam's cells are free"), Laser->Cells.ContainsByPredicate([](const FLevelTileCell& Cell) { return Cell.Role == ERole::Free; }));

	const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	for (const ALevelTileActor* Tile : TArray<const ALevelTileActor*>{Ritual, Laser})
	{
		const TArray<FLevelTileIssue> Issues = LevelTileValidation::CheckInWorld(*Fixture.World, Tile->GetClass(), Geometry);
		for (const FLevelTileIssue& Issue : Issues)
		{
			AddError(FString::Printf(TEXT("%s: %s"), *Tile->GetName(), *Issue.Message));
		}
	}
	TestTrue(TEXT("In the corridor set"), HasTile(TEXT("/Game/Levels/TileSets/Common/Common/Corridor_Grey/DA_TileSet_CorridorStyle_Grey.DA_TileSet_CorridorStyle_Grey"), Laser));
	TestTrue(TEXT("In an arena set"), HasTile(TEXT("/Game/Levels/TileSets/Common/Common/Arena_Security/DA_TileSet_ArenaStyle_Security.DA_TileSet_ArenaStyle_Security"), Laser));
	TestFalse(TEXT("Not in the shop set"), HasTile(TEXT("/Game/Levels/TileSets/Common/Common/Shop_Market/DA_TileSet_ShopStyle_Market.DA_TileSet_ShopStyle_Market"), Laser));
	return true;
}

#endif
