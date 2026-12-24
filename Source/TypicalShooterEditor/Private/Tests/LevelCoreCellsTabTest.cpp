// The "Cells" tab of the core editor (CoreEditor R4): it shows the core's cells and clicks edit them.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InputCoreTypes.h"
#include "Tests/CoreTestContent.h"
#include "LevelGen/Rooms/LevelCoreSlots.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Tiles/LevelSlots.h"
#include "LevelGen/Tiles/LevelCoreTileActor.h"
#include "LevelTileEditor/LevelCoreCellsEdit.h"
#include "LevelTileEditor/SLevelCoreCellsPanel.h"
#include "UObject/Package.h"

namespace LevelCoreCellsTabTest
{
	/** A grey core of its own, without cells. */
	ALevelCoreTileActor* MakeCore(const TCHAR* Name)
	{
		UPackage* Package = CreatePackage(*FString::Printf(TEXT("/Temp/LevelCoreCellsTabTest/%s"), Name));
		ALevelCoreTileActor* Core = NewObject<ALevelCoreTileActor>(Package, CoreTestContent::GetPrefab(Name), Name, RF_Public | RF_Standalone | RF_Transactional);
		Core->Cells.Reset();
		return Core;
	}

	void Discard(UObject* Asset)
	{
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
	ALevelCoreTileActor* Core = MakeCore(TEXT("Pedestal"));
	ALevelCoreTileActor* Ritual = MakeCore(TEXT("Ritual"));
	const TSharedRef<SLevelCoreCellsPanel> Panel = SNew(SLevelCoreCellsPanel).Core(Core);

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

	// Slot markers: the core's slots counted on their cells (view only).
	const TSharedRef<SLevelCoreCellsPanel> RitualPanel = SNew(SLevelCoreCellsPanel).Core(Ritual);
	const TArray<FLevelCoreSlotCell> Groups = LevelCoreSlots::GroupByCell(LevelSlots::Collect(CoreTestContent::GetPrefab(TEXT("Ritual"))),
		FLevelCell(0, 0, 0), 0, FLevelRoomGeometry::FromSettings());
	TestTrue(TEXT("The ritual core has slots"), !Groups.IsEmpty());
	int32 Marked = 0;
	for (const FLevelCoreSlotCell& Group : Groups)
	{
		TestEqual(TEXT("Its cell counts its slots"), RitualPanel->GetSlotCount(Group.Cell.Hex), Group.Slots.Num());
		Marked += RitualPanel->GetSlotCount(Group.Cell.Hex);
	}
	TestTrue(TEXT("Every slot is marked"), Marked > 0);
	TestEqual(TEXT("A cell without slots has none"), RitualPanel->GetSlotCount(FHhAxialCoord(-3, 0)), 0);

	Discard(Ritual);
	Discard(Core);
	return true;
}

#endif
