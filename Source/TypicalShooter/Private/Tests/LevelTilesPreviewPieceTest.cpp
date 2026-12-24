// Tests for the piece a tile preview shows a chamfer role on: the chamfer of the role's own kind (ChamferKinds R7).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Rooms/LevelCorridorOutline.h"
#include "LevelGen/Tiles/LevelTilePreviewPiece.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesPreviewPieceTest, "TypicalShooter.LevelTiles.PreviewPiece",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelTilesPreviewPieceTest::RunTest(const FString& Parameters)
{
	const FLevelRoomPiece Corner = LevelTilePreviewPiece::Make(ELevelTileRole::ChamferCorner, ELevelRoomKind::Corridor, 1);
	const FLevelRoomPiece Half = LevelTilePreviewPiece::Make(ELevelTileRole::ChamferHalf, ELevelRoomKind::Corridor, 1);
	TestEqual(TEXT("ChamferCorner shows a cut corner"), Corner.Chamfer.Kind, ELevelChamferKind::Corner);
	TestEqual(TEXT("ChamferHalf shows a half cut"), Half.Chamfer.Kind, ELevelChamferKind::Half);
	TestEqual(TEXT("... of the length of its kind"), (Half.Chamfer.End - Half.Chamfer.Start).Size(), LevelCorridorOutline::GetLength(ELevelChamferKind::Half), 1e-6);
	TestEqual(TEXT("... and the corner's"), (Corner.Chamfer.End - Corner.Chamfer.Start).Size(), LevelCorridorOutline::GetLength(ELevelChamferKind::Corner), 1e-6);
	return true;
}

#endif
