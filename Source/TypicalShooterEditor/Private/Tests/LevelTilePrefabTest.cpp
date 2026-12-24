// Tests for "Create Prefab" and the preview context of the tile editor (LevelTiles R11).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Editor.h"
#include "Engine/Blueprint.h"
#include "LevelTileEditor/LevelTileEditorSettings.h"
#include "Tests/ChamferTestContent.h"
#include "Tests/TileTestContent.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTilePreview.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelTileEditor/LevelTileAssetEditor.h"
#include "LevelTileEditor/LevelTileEditorScene.h"
#include "LevelTileEditor/LevelTilePrefabs.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "UObject/Package.h"

namespace LevelTilePrefabTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	ULevelTile* MakeTileAsset(const TCHAR* Name, const ELevelTileRole Role, UClass* Prefab)
	{
		UPackage* Package = CreatePackage(*FString::Printf(TEXT("/Temp/LevelTilePrefabTest/%s"), Name));
		ULevelTile* Tile = NewObject<ULevelTile>(Package, Name, RF_Public | RF_Standalone | RF_Transactional);
		Tile->Role = Role;
		Tile->Prefab = Prefab;
		return Tile;
	}

	ULevelTileSet* MakeTemplate()
	{
		ULevelTileSet* Set = NewObject<ULevelTileSet>();
		ULevelTile* Filtered = NewObject<ULevelTile>();
		Filtered->Role = ELevelTileRole::Floor;
		Filtered->Prefab = TileTestContent::GetPrefab(ELevelTileRole::Floor);
		ULevelTile* General = NewObject<ULevelTile>();
		General->Role = ELevelTileRole::Floor;
		General->Prefab = TileTestContent::GetPrefab(ELevelTileRole::Floor);
		Set->AddTile(Filtered);
		Set->AddTile(General);
		return Set;
	}

	void Discard(UObject* Asset)
	{
		if (Asset)
		{
			GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->CloseAllEditorsForAsset(Asset);
			Asset->ClearFlags(RF_Public | RF_Standalone);
			Asset->MarkAsGarbage();
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTileEditorCreatePrefabTest, "TypicalShooter.LevelTileEditor.CreatePrefab", LevelTilePrefabTest::Flags)
bool FLevelTileEditorCreatePrefabTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilePrefabTest;
	const ULevelTileSet* Template = MakeTemplate();

	ULevelTile* Empty = MakeTileAsset(TEXT("DA_Tile_NewFloor"), ELevelTileRole::Floor, nullptr);
	TestTrue(TEXT("No prefab: the template set's general tile of the role is the parent"),
		LevelTilePrefabs::GetParentClass(*Empty, Template) == TileTestContent::GetPrefab(ELevelTileRole::Floor));
	UBlueprint* Created = LevelTilePrefabs::CreatePrefab(*Empty, Template);
	if (TestNotNull(TEXT("A blueprint is created"), Created))
	{
		TestTrue(TEXT("... a child of the parent"), Created->ParentClass == TileTestContent::GetPrefab(ELevelTileRole::Floor));
		TestTrue(TEXT("... next to the tile"), FPackageName::GetLongPackagePath(Created->GetPackage()->GetName()) == FPackageName::GetLongPackagePath(Empty->GetPackage()->GetName()));
		TestTrue(TEXT("... named after it"), Created->GetName().StartsWith(TEXT("BP_Tile_NewFloor")));
		TestTrue(TEXT("The tile takes it as its prefab"), Created->GeneratedClass && Empty->Prefab.Get() == Created->GeneratedClass);
	}

	ULevelTile* Existing = MakeTileAsset(TEXT("DA_Tile_MyFloor"), ELevelTileRole::Floor, TileTestContent::GetPrefab(ELevelTileRole::Floor));
	TestTrue(TEXT("A prefab already set is the parent"), LevelTilePrefabs::GetParentClass(*Existing, Template) == TileTestContent::GetPrefab(ELevelTileRole::Floor));

	ULevelTile* Wall = MakeTileAsset(TEXT("DA_Tile_NoTemplate"), ELevelTileRole::Wall, nullptr);
	TestNull(TEXT("No prefab and no template of the role: no parent"), LevelTilePrefabs::GetParentClass(*Wall, Template));
	TestNull(TEXT("... nothing created"), LevelTilePrefabs::CreatePrefab(*Wall, Template));
	TestTrue(TEXT("... the tile is untouched"), Wall->Prefab.IsNull());

	Discard(Created);
	Discard(Empty);
	Discard(Existing);
	Discard(Wall);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTileEditorContextTest, "TypicalShooter.LevelTileEditor.TileContext", LevelTilePrefabTest::Flags)
bool FLevelTileEditorContextTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilePrefabTest;
	ULevelTile* Tile = MakeTileAsset(TEXT("DA_Tile_Context"), ELevelTileRole::ChamferCorner, ChamferTestContent::GetPlain());
	UAssetEditorSubsystem* Editors = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
	Editors->OpenEditorForAsset(Tile);
	IAssetEditorInstance* Instance = Editors->FindEditorForAsset(Tile, false);
	if (!TestTrue(TEXT("The tile editor is open"), Instance && Instance->GetEditorName() == LevelTileEditorWindows::Get(ELevelTileEditorWindow::Tile).Toolkit))
	{
		Discard(Tile);
		return false;
	}
	FLevelTileAssetEditor* Editor = static_cast<FLevelTileAssetEditor*>(Instance);
	Editor->SetContext(ELevelRoomKind::BigArena, 2);
	const ALevelTilePreview* Preview = Editor->GetScene().GetTilePreview();
	TestTrue(TEXT("The preview stands in the chosen room kind"), Preview && Preview->RoomKind == ELevelRoomKind::BigArena);
	TestTrue(TEXT("... with the chosen height"), Preview && Preview->LayerCount == 2);
	Discard(Tile);
	return true;
}

#endif
