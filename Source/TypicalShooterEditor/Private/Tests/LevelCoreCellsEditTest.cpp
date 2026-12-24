// Edits of a room core's cells in the core editor (CoreEditor R4): paint, erase, undo, cells from the prefab's points.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Editor.h"
#include "Tests/CoreTestContent.h"
#include "Tests/LevelTileTestPieces.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Tiles/LevelCoreTileActor.h"
#include "LevelTileEditor/LevelCoreCellsEdit.h"
#include "UObject/Package.h"

namespace LevelCoreCellsEditTest
{
	/** A pedestal without cells. */
	ALevelCoreTileActor* MakeCore(const TCHAR* Name)
	{
		UPackage* Package = CreatePackage(*FString::Printf(TEXT("/Temp/LevelCoreCellsEditTest/%s"), Name));
		ALevelCoreTileActor* Core = NewObject<ALevelCoreTileActor>(Package, CoreTestContent::GetPrefab(TEXT("Pedestal")), Name, RF_Public | RF_Standalone | RF_Transactional);
		Core->Cells.Reset();
		return Core;
	}

	void Discard(UObject* Asset)
	{
		Asset->ClearFlags(RF_Public | RF_Standalone);
		Asset->MarkAsGarbage();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTileEditorCoreCellsTest, "TypicalShooter.LevelTileEditor.CoreCells",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelTileEditorCoreCellsTest::RunTest(const FString& Parameters)
{
	using namespace LevelCoreCellsEditTest;
	using ERole = ELevelTileCellRole;
	ALevelCoreTileActor* Core = MakeCore(TEXT("CoreEditTest"));
	int32 Changes = 0;
	const FDelegateHandle Handle = FCoreUObjectDelegates::OnObjectPropertyChanged.AddLambda([&](UObject* Object, FPropertyChangedEvent&)
	{
		Changes += Object == Core ? 1 : 0;
	});

	TestTrue(TEXT("An empty core is its Solid anchor"), LevelCoreCellsEdit::GetRole(*Core, FHhAxialCoord(0, 0)) == ERole::Solid);
	TestTrue(TEXT("Paint a free cell"), LevelCoreCellsEdit::Paint(*Core, FHhAxialCoord(1, 0), ERole::Free));
	TestEqual(TEXT("The anchor came first"), Core->Cells.Num(), 2);
	TestTrue(TEXT("Anchor Solid"), LevelCoreCellsEdit::GetRole(*Core, FHhAxialCoord(0, 0)) == ERole::Solid);
	TestTrue(TEXT("Painted Free"), LevelCoreCellsEdit::GetRole(*Core, FHhAxialCoord(1, 0)) == ERole::Free);
	TestEqual(TEXT("The window heard of it"), Changes, 1);
	TestFalse(TEXT("The same role again changes nothing"), LevelCoreCellsEdit::Paint(*Core, FHhAxialCoord(1, 0), ERole::Free));
	TestEqual(TEXT("No change, no notice"), Changes, 1);

	TestTrue(TEXT("Repaint as cover"), LevelCoreCellsEdit::Paint(*Core, FHhAxialCoord(1, 0), ERole::Cover));
	TestEqual(TEXT("Repainting keeps the count"), Core->Cells.Num(), 2);
	TestFalse(TEXT("The anchor is never erased"), LevelCoreCellsEdit::Erase(*Core, FHhAxialCoord(0, 0)));
	TestFalse(TEXT("A missing cell is not erased"), LevelCoreCellsEdit::Erase(*Core, FHhAxialCoord(3, 3)));
	TestTrue(TEXT("Erase the cover cell"), LevelCoreCellsEdit::Erase(*Core, FHhAxialCoord(1, 0)));
	TestFalse(TEXT("Erased"), LevelCoreCellsEdit::GetRole(*Core, FHhAxialCoord(1, 0)).IsSet());

	TestTrue(TEXT("Undo the erase"), GEditor->UndoTransaction());
	TestTrue(TEXT("Undone: the cover cell is back"), LevelCoreCellsEdit::GetRole(*Core, FHhAxialCoord(1, 0)) == ERole::Cover);
	TestTrue(TEXT("Redo it"), GEditor->RedoTransaction());
	TestFalse(TEXT("Redone: erased again"), LevelCoreCellsEdit::GetRole(*Core, FHhAxialCoord(1, 0)).IsSet());

	// The pedestal's reward point stands over its anchor: a Walkable anchor becomes a reward cell, a Solid one stays.
	const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	TestEqual(TEXT("A Solid anchor keeps its role"), LevelCoreCellsEdit::FillFromPrefab(*Core, Geometry), 0);
	LevelCoreCellsEdit::Paint(*Core, FHhAxialCoord(0, 0), ERole::Walkable);
	TestEqual(TEXT("A Walkable anchor takes the reward point"), LevelCoreCellsEdit::FillFromPrefab(*Core, Geometry), 1);
	TestTrue(TEXT("The anchor is a reward cell"), LevelCoreCellsEdit::GetRole(*Core, FHhAxialCoord(0, 0)) == ERole::RewardPoint);
	TestEqual(TEXT("Nothing left to mark"), LevelCoreCellsEdit::FillFromPrefab(*Core, Geometry), 0);

	FCoreUObjectDelegates::OnObjectPropertyChanged.Remove(Handle);
	Discard(Core);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTileEditorCoreCellsChildrenTest, "TypicalShooter.LevelTileEditor.CoreCellsChildren",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FLevelTileEditorCoreCellsChildrenTest::RunTest(const FString& Parameters)
{
	ALevelTileTestFreeCellsCore* Parent = GetMutableDefault<ALevelTileTestFreeCellsCore>();
	const TArray<FLevelTileCell> Own = Parent->Cells;
	const ALevelTileTestFreeCellsCore* Same = NewObject<ALevelTileTestFreeCellsCore>();
	ALevelTileTestFreeCellsCore* Changed = NewObject<ALevelTileTestFreeCellsCore>();
	Changed->Cells.Pop();
	TestTrue(TEXT("A cell of the class is painted"), LevelCoreCellsEdit::Paint(*Parent, FHhAxialCoord(0, 2), ELevelTileCellRole::Free));
	TestEqual(TEXT("What had the class's cells follows it"), Same->Cells.Num(), Own.Num() + 1);
	TestEqual(TEXT("What had its own keeps them"), Changed->Cells.Num(), Own.Num() - 1);
	Parent->Cells = Own;
	return true;
}

#endif
