// Tests for the asset editor window of a level tile set (LevelTiles R12).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Editor.h"
#include "LevelGen/Rooms/LevelCover.h"
#include "LevelTileEditor/LevelTileEditorSettings.h"
#include "Tests/TileTestContent.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTilePreview.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelTileEditor/LevelTileEditorScene.h"
#include "LevelTileEditor/LevelTileSetAssetEditor.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "UObject/Package.h"
#include "Tests/TileTestContent.h"

namespace LevelTileSetEditorTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	ULevelTile* MakeTile(UObject* Outer, const ELevelTileRole Role, UClass* Prefab)
	{
		ULevelTile* Tile = NewObject<ULevelTile>(Outer);
		Tile->Role = Role;
		Tile->Prefab = Prefab;
		return Tile;
	}

	void Discard(UObject* Asset)
	{
		GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->CloseAllEditorsForAsset(Asset);
		Asset->ClearFlags(RF_Public | RF_Standalone);
		Asset->MarkAsGarbage();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTileEditorSetEditorTest, "TypicalShooter.LevelTileEditor.SetEditor", LevelTileSetEditorTest::Flags)
bool FLevelTileEditorSetEditorTest::RunTest(const FString& Parameters)
{
	using namespace LevelTileSetEditorTest;
	UPackage* Package = CreatePackage(TEXT("/Temp/LevelTileSetEditorTest/DA_TileSet_Test"));
	ULevelTileSet* Set = NewObject<ULevelTileSet>(Package, TEXT("DA_TileSet_Test"), RF_Public | RF_Standalone | RF_Transactional);
	ULevelTile* Cover = MakeTile(Set, ELevelTileRole::Cover, TileTestContent::GetPrefab(ELevelTileRole::Cover));
	ULevelTile* Floor = MakeTile(Set, ELevelTileRole::Floor, TileTestContent::GetPrefab(ELevelTileRole::Floor));
	ULevelTile* ArenaFloor = MakeTile(Set, ELevelTileRole::Floor, TileTestContent::GetPrefab(ELevelTileRole::Floor));
	Set->AddTile(Cover);
	Set->AddTile(Floor);
	Set->AddTile(ArenaFloor);
	Set->Roles.FindByPredicate([](const FLevelTileSetRole& Role) { return Role.Role == ELevelTileRole::Cover; })->Entries.AddDefaulted();

	UAssetEditorSubsystem* Editors = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
	Editors->OpenEditorForAsset(Set);
	IAssetEditorInstance* Instance = Editors->FindEditorForAsset(Set, false);
	if (!TestTrue(TEXT("The set opens in the set editor"), Instance && Instance->GetEditorName() == LevelTileEditorWindows::Get(ELevelTileEditorWindow::Set).Toolkit))
	{
		Discard(Set);
		return false;
	}
	FLevelTileSetAssetEditor* Editor = static_cast<FLevelTileSetAssetEditor*>(Instance);
	TestTrue(TEXT("A tab lists the tiles"), Editor->GetTabManager()->FindExistingLiveTab(FTabId(LevelTileEditorWindows::GetId(ELevelTileEditorTab::Tiles))).IsValid());

	const TArray<const ULevelTile*> Listed = Editor->GetListedTiles();
	TestEqual(TEXT("Every tile is listed, empty entries are not"), Listed.Num(), 3);
	TestTrue(TEXT("... by role (floors before covers)"), Listed.Num() == 3 && Listed[0]->Role == ELevelTileRole::Floor && Listed[2] == Cover);
	TestTrue(TEXT("The first one is shown"), Editor->GetSelectedTile() == Listed[0] && Editor->GetScene().GetTilePreview()->Tile == Listed[0]);

	Editor->SelectTile(Cover);
	const AActor* Shown = Editor->GetScene().GetTilePreview()->GetPrefabActor();
	TestTrue(TEXT("A chosen tile is shown"), Shown && Shown->IsA<ALevelCover>());
	const int32 SetIssues = LevelTileValidation::CheckSet(*Set).Num();
	TestTrue(TEXT("The set has issues (an empty entry, roles without a general tile)"), SetIssues > 0);
	TestEqual(TEXT("Issues: the set's and the shown tile's"), Editor->GetIssues().Num(), SetIssues + Editor->GetScene().GetIssues().Num());

	Editor->SelectTile(Floor);
	Editor->NextVariant();
	TestTrue(TEXT("Next Variant: the other tile of the role"), Editor->GetSelectedTile() == ArenaFloor);
	Editor->NextVariant();
	TestTrue(TEXT("... and round again"), Editor->GetSelectedTile() == Floor);

	FProperty* Property = ULevelTile::StaticClass()->FindPropertyByName(GET_MEMBER_NAME_CHECKED(ULevelTile, Role));
	Floor->PreEditChange(Property);
	Floor->Role = ELevelTileRole::Wall;
	FPropertyChangedEvent Event(Property, EPropertyChangeType::ValueSet);
	Floor->PostEditChangeProperty(Event);
	TestTrue(TEXT("Editing a tile of the set rebuilds: a floor slab as a wall has errors"),
		Editor->GetIssues().ContainsByPredicate([](const FLevelTileIssue& Issue) { return Issue.Severity == ELevelTileIssueSeverity::Error; }));

	Discard(Set);
	return true;
}

#endif
