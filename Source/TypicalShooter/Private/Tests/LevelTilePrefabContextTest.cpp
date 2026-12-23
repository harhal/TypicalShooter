// A generated tile actor receives its level, spatial, neighbor and look context (BiomeSettings T3/T4).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
#include "TileTestContent.h"
#include "LevelGen/LevelTheme.h"
#include "LevelGen/Rooms/LevelPieceSpawner.h"
#include "LevelGen/Rooms/LevelRoomStyle.h"
#include "LevelGen/Tiles/LevelTilePrefabActor.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "Materials/Material.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilePrefabContextTest, "TypicalShooter.LevelTiles.PrefabContext",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FLevelTilePrefabContextTest::RunTest(const FString& Parameters)
{
	ShootingTest::FWorldFixture Fixture;
	FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	Geometry.TileSize = 800.f;
	Geometry.LayerHeight = 600.f;
	ULevelTile* Floor = NewObject<ULevelTile>();
	Floor->Role = ELevelTileRole::Floor;
	Floor->Prefab = TileTestContent::GetPrefab(ELevelTileRole::Floor);
	ULevelTile* Wall = NewObject<ULevelTile>();
	Wall->Role = ELevelTileRole::Wall;
	Wall->Prefab = TileTestContent::GetPrefab(ELevelTileRole::Floor);
	ULevelTileSet* Set = NewObject<ULevelTileSet>();
	Set->AddTile(Floor);
	Set->AddTile(Wall);
	ULevelTheme* Theme = NewObject<ULevelTheme>();
	Theme->ThemeMaterial = TSoftObjectPtr<UMaterialInterface>(NewObject<UMaterial>());
	ULevelRoomStyle* Style = NewObject<ULevelRoomStyle>();
	Style->TileSet = Set;
	FLevelMaterialOverride& Override = Style->MaterialOverrides.AddDefaulted_GetRef();
	Override.Role = ELevelTileRole::Floor;
	Override.Material = TSoftObjectPtr<UMaterialInterface>(NewObject<UMaterial>());

	FLevelRoomPiece A;
	A.Kind = ELevelRoomPieceKind::Floor;
	A.Cell = FLevelCell(0, 0, 0);
	FLevelRoomPiece B;
	B.Kind = ELevelRoomPieceKind::Wall;
	B.Cell = FLevelCell(1, 0, 0);
	FLevelPieceSpawner Spawner(*Fixture.World, Geometry);
	Spawner.LevelNumber = 7;
	Spawner.Theme = Theme;
	Spawner.GetStyle = [Style](const FLevelRoomPiece&) { return Style; };
	Spawner.SpawnAll({A, B}, 1234);
	TestEqual(TEXT("Both tile prefabs spawn"), Spawner.GetSpawned().Num(), 2);
	if (Spawner.GetSpawned().Num() != 2) return false;
	const ALevelTilePrefabActor* FloorActor = Cast<ALevelTilePrefabActor>(Spawner.GetSpawned()[0]);
	const ALevelTilePrefabActor* WallActor = Cast<ALevelTilePrefabActor>(Spawner.GetSpawned()[1]);
	TestNotNull(TEXT("Generated tile derives from the context actor"), FloorActor);
	if (!FloorActor || !WallActor) return false;
	const FLevelTilePrefabContext& Context = FloorActor->GetTileContext();
	TestEqual(TEXT("Role supplied"), Context.Role, ELevelTileRole::Floor);
	TestEqual(TEXT("Level number supplied"), Context.LevelNumber, 7);
	TestEqual(TEXT("Axial cell supplied"), Context.Cell, FIntVector(0, 0, 0));
	TestTrue(TEXT("Adjacent wall is supplied as neighbor context"), Context.Neighbors.ContainsByPredicate([](const FLevelTileNeighborContext& N)
	{
		return N.Role == ELevelTileRole::Wall && N.RelativeCell == FIntPoint(1, 0);
	}));
	TestTrue(TEXT("Theme material supplied"), !Context.ThemeMaterial.IsNull());
	TestTrue(TEXT("Role material override supplied"), !Context.MaterialOverride.IsNull());
	TestTrue(TEXT("Position correction changes the deterministic seed"), Context.Seed != WallActor->GetTileContext().Seed);
	TestNotNull(TEXT("Editable bounds preview exists"), FloorActor->BoundsPreview.Get());
	return true;
}

#endif
