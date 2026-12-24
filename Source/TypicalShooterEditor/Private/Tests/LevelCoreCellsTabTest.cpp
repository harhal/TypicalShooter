// The "Cells" tab of the core editor (CoreEditor R4): only cores have it; it shows the core's cells and clicks edit them.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Editor.h"
#include "InputCoreTypes.h"
#include "LevelTileEditor/LevelTileEditorSettings.h"
#include "Tests/CoreTestContent.h"
#include "Tests/TileTestContent.h"
#include "LevelGen/Rooms/LevelCoreSlots.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Tiles/LevelSlots.h"
#include "LevelGen/Tiles/LevelCoreTile.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelTileEditor/LevelCoreCellsEdit.h"
#include "LevelTileEditor/LevelTileAssetEditor.h"
#include "LevelTileEditor/SLevelCoreCellsPanel.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "UObject/Package.h"

namespace LevelCoreCellsTabTest
{
	template <typename TTile>
	TTile* MakeAsset(const TCHAR* Name)
	{
		UPackage* Package = CreatePackage(*FString::Printf(TEXT("/Temp/LevelCoreCellsTabTest/%s"), Name));
		return NewObject<TTile>(Package, Name, RF_Public | RF_Standalone | RF_Transactional);
	}

	FLevelTileAssetEditor* Open(UObject* Asset)
	{
		UAssetEditorSubsystem* Editors = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
		Editors->OpenEditorForAsset(Asset);
		IAssetEditorInstance* Instance = Editors->FindEditorForAsset(Asset, false);
		return Instance && Instance->GetEditorName() == LevelTileEditorWindows::Get(ELevelTileEditorWindow::Tile).Toolkit ? static_cast<FLevelTileAssetEditor*>(Instance) : nullptr;
	}

	void Discard(UObject* Asset)
	{
		GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->CloseAllEditorsForAsset(Asset);
		Asset->ClearFlags(RF_Public | RF_Standalone);
		Asset->MarkAsGarbage();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTileEditorCoreCellsTabTest, "TypicalShooter.LevelTileEditor.CoreCellsTab",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelTileEditorCoreCellsTabTest::RunTest(const FString& Parameters)
{
	using namespace LevelCoreCellsTabTest;
	using ERole = ELevelTileCellRole;
	ULevelTile* Floor = MakeAsset<ULevelTile>(TEXT("DA_Tile_CellsTabFloor"));
	Floor->Role = ELevelTileRole::Floor;
	Floor->Prefab = TileTestContent::GetPrefab(ELevelTileRole::Floor);
	ULevelCoreTile* Core = MakeAsset<ULevelCoreTile>(TEXT("DA_Core_CellsTab"));
	Core->Prefab = CoreTestContent::GetPrefab(TEXT("Pedestal"));

	FLevelTileAssetEditor* FloorEditor = Open(Floor);
	FLevelTileAssetEditor* CoreEditor = Open(Core);
	if (!TestTrue(TEXT("Both open in the tile editor"), FloorEditor && CoreEditor))
	{
		Discard(Floor);
		Discard(Core);
		return false;
	}
	TestFalse(TEXT("A plain tile has no cells tab"), FloorEditor->GetCellsPanel().IsValid());
	const TSharedPtr<SLevelCoreCellsPanel> Panel = CoreEditor->GetCellsPanel();
	if (TestTrue(TEXT("A core has the cells tab"), Panel.IsValid()))
	{
		TestEqual(TEXT("The grid shows three rings around the anchor"), Panel->GetCells().Num(), 37);
		TestTrue(TEXT("It shows the Solid anchor"), Panel->GetShownRole(FHhAxialCoord(0, 0)) == ERole::Solid);
		TestFalse(TEXT("... and nothing else"), Panel->GetShownRole(FHhAxialCoord(1, 0)).IsSet());

		Panel->SetBrush(ERole::Cover);
		Panel->HandleCellClicked(FHhAxialCoord(1, 0), EKeys::LeftMouseButton);
		TestTrue(TEXT("A left click paints the brush into the core"), LevelCoreCellsEdit::GetRole(*Core, FHhAxialCoord(1, 0)) == ERole::Cover);
		TestTrue(TEXT("... and the grid shows it"), Panel->GetShownRole(FHhAxialCoord(1, 0)) == ERole::Cover);
		Panel->HandleCellClicked(FHhAxialCoord(1, 0), EKeys::RightMouseButton);
		TestFalse(TEXT("A right click erases it"), Panel->GetShownRole(FHhAxialCoord(1, 0)).IsSet());
		Panel->HandleCellClicked(FHhAxialCoord(0, 0), EKeys::RightMouseButton);
		TestTrue(TEXT("The anchor stays"), Panel->GetShownRole(FHhAxialCoord(0, 0)) == ERole::Solid);

		Panel->SetBrush(ERole::Walkable);
		Panel->HandleCellClicked(FHhAxialCoord(0, 0), EKeys::LeftMouseButton);
		TestEqual(TEXT("From Prefab marks the pedestal's reward cell"), Panel->FillFromPrefab(), 1);
		TestTrue(TEXT("The anchor holds the reward"), Panel->GetShownRole(FHhAxialCoord(0, 0)) == ERole::RewardPoint);

		// Slot markers: the prefab's slots counted on their cells (view only), following a prefab change.
		Core->Prefab = CoreTestContent::GetPrefab(TEXT("Ritual"));
		const TArray<FLevelCoreSlotCell> Groups = LevelCoreSlots::GroupByCell(LevelSlots::Collect(CoreTestContent::GetPrefab(TEXT("Ritual"))),
			FLevelCell(0, 0, 0), 0, FLevelRoomGeometry::FromSettings());
		TestTrue(TEXT("The ritual core has slots"), !Groups.IsEmpty());
		int32 Marked = 0;
		for (const FLevelCoreSlotCell& Group : Groups)
		{
			TestEqual(TEXT("Its cell counts its slots"), Panel->GetSlotCount(Group.Cell.Hex), Group.Slots.Num());
			Marked += Panel->GetSlotCount(Group.Cell.Hex);
		}
		TestTrue(TEXT("Every slot is marked"), Marked > 0);
		TestEqual(TEXT("A cell without slots has none"), Panel->GetSlotCount(FHhAxialCoord(-3, 0)), 0);
	}

	Discard(Floor);
	Discard(Core);
	return true;
}

#endif
