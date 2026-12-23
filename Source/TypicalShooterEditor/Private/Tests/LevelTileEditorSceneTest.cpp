// Tests for the preview scene of the level tile asset editors (LevelTiles R10, R11, R13).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Rooms/LevelCover.h"
#include "Tests/ChamferTestContent.h"
#include "LevelGen/Tiles/LevelStylePreview.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTilePreview.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/LevelTheme.h"
#include "LevelTileEditor/LevelTileEditorScene.h"
#include "Materials/Material.h"
#include "Tests/TileTestContent.h"

namespace LevelTileEditorSceneTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	ULevelTile* MakeTile(const ELevelTileRole Role, UClass* Prefab)
	{
		ULevelTile* Tile = NewObject<ULevelTile>();
		Tile->Role = Role;
		Tile->Prefab = Prefab;
		return Tile;
	}

	bool HasError(const TArray<FLevelTileIssue>& Issues)
	{
		return Issues.ContainsByPredicate([](const FLevelTileIssue& Issue) { return Issue.Severity == ELevelTileIssueSeverity::Error; });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTileEditorTileSceneTest, "TypicalShooter.LevelTileEditor.TileScene", LevelTileEditorSceneTest::Flags)
bool FLevelTileEditorTileSceneTest::RunTest(const FString& Parameters)
{
	using namespace LevelTileEditorSceneTest;
	FLevelTileEditorScene Scene;
	Scene.ShowTile(MakeTile(ELevelTileRole::Cover, TileTestContent::GetPrefab(ELevelTileRole::Cover)), nullptr, ELevelRoomKind::Corridor, 1);

	const ALevelTilePreview* Preview = Scene.GetTilePreview();
	if (!TestNotNull(TEXT("A tile preview in the scene"), Preview))
	{
		return false;
	}
	TestTrue(TEXT("... in the scene's own world"), Preview->GetWorld() == Scene.GetWorld());
	const AActor* Shown = Preview->GetPrefabActor();
	TestTrue(TEXT("The prefab is shown"), Shown && Shown->IsA<ALevelCover>());
	TestTrue(TEXT("A fitting tile has no issues"), Scene.GetIssues().IsEmpty());
	TestTrue(TEXT("The camera has something to frame"), Scene.GetBounds().IsValid != 0);
	TestNull(TEXT("No style preview"), Scene.GetStylePreview());

	Scene.ShowTile(MakeTile(ELevelTileRole::Floor, ChamferTestContent::GetPlain()), nullptr, ELevelRoomKind::Corridor, 1);
	TestTrue(TEXT("A chamfer as a floor: errors with their severity"), HasError(Scene.GetIssues()));
	TestTrue(TEXT("... the same preview is reused"), Scene.GetTilePreview() == Preview);

	Scene.ShowTile(nullptr, nullptr, ELevelRoomKind::Corridor, 1);
	TestTrue(TEXT("No tile: nothing shown"), Scene.GetTilePreview()->GetPrefabActor() == nullptr);
	TestTrue(TEXT("... and nothing to report"), Scene.GetIssues().IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTileEditorThemeSceneTest, "TypicalShooter.LevelTileEditor.ThemeScene", LevelTileEditorSceneTest::Flags)
bool FLevelTileEditorThemeSceneTest::RunTest(const FString& Parameters)
{
	const ULevelTileSet* Set = LoadObject<ULevelTileSet>(nullptr, TEXT("/Game/Levels/TileSets/Common/Common/Common/DA_TileSet_GreyRooms.DA_TileSet_GreyRooms"));
	if (!TestNotNull(TEXT("Grey tile set"), Set))
	{
		return false;
	}
	ULevelTheme* Theme = NewObject<ULevelTheme>();
	Theme->ThemeMaterial = NewObject<UMaterial>();
	Theme->Colors.bBaseColor = true;

	FLevelTileEditorScene Scene;
	Scene.ShowTheme(Theme, Set, nullptr);
	const ALevelStylePreview* Preview = Scene.GetStylePreview();
	if (!TestNotNull(TEXT("A style preview in the scene"), Preview))
	{
		return false;
	}
	TestTrue(TEXT("... in the scene's own world"), Preview->GetWorld() == Scene.GetWorld());
	TestTrue(TEXT("The mini layout is built"), Preview->GetPieces().Num() > 50);
	TestEqual(TEXT("The theme's issues"), Scene.GetIssues().Num(), LevelTileValidation::CheckTheme(*Theme).Num());
	TestTrue(TEXT("... a colour its master material cannot take"), Scene.GetIssues().Num() > 0);
	TestTrue(TEXT("The camera has something to frame"), Scene.GetBounds().IsValid != 0);
	TestNull(TEXT("No tile preview"), Scene.GetTilePreview());

	Scene.ShowTile(nullptr, nullptr, ELevelRoomKind::Corridor, 1);
	TestNull(TEXT("Showing a tile takes the theme preview away"), Scene.GetStylePreview());
	return true;
}

#endif
