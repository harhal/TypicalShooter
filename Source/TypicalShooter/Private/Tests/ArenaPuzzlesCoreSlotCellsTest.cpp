// The slots of a room core stand on their own cells (CoreEditor R3a): the cell comes from the slot's place in the prefab,
// turned with the core.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Rooms/LevelCoreSlots.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"

namespace ArenaPuzzlesCoreSlotCellsTest
{
	FLevelTileSlot MakeSlot(const FLevelRoomGeometry& Geometry, const int32 Q, const int32 R)
	{
		FLevelTileSlot Slot;
		Slot.Transform = FTransform(Geometry.GetCellLocation(FLevelCell(Q, R, 0)) - Geometry.GetCellLocation(FLevelCell(0, 0, 0)) + FVector(50.0, 0.0, 120.0));
		Slot.Kinds = 1;
		return Slot;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesCoreSlotCellsTest, "TypicalShooter.ArenaPuzzles.CoreSlotCells",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FArenaPuzzlesCoreSlotCellsTest::RunTest(const FString& Parameters)
{
	using namespace ArenaPuzzlesCoreSlotCellsTest;
	FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	const FLevelCell Anchor(4, -2, 1);
	// Two slots on the anchor, one on the right cell, one on the top right one.
	const TArray<FLevelTileSlot> Slots = {MakeSlot(Geometry, 0, 0), MakeSlot(Geometry, 1, 0), MakeSlot(Geometry, 0, 0), MakeSlot(Geometry, 1, -1)};

	const TArray<FLevelCoreSlotCell> Unturned = LevelCoreSlots::GroupByCell(Slots, Anchor, 0, Geometry);
	TestEqual(TEXT("Three cells"), Unturned.Num(), 3);
	TestTrue(TEXT("The anchor holds two slots"), Unturned.Num() == 3 && Unturned[0].Cell == Anchor && Unturned[0].Slots.Num() == 2);
	TestTrue(TEXT("The right cell holds one"), Unturned.Num() == 3 && Unturned[1].Cell == FLevelCell(5, -2, 1) && Unturned[1].Slots.Num() == 1);
	TestTrue(TEXT("The top right cell holds one"), Unturned.Num() == 3 && Unturned[2].Cell == FLevelCell(5, -3, 1));

	// Turned one step: right -> bottom right, top right -> right (as the core's cells turn).
	const TArray<FLevelCoreSlotCell> Turned = LevelCoreSlots::GroupByCell(Slots, Anchor, 1, Geometry);
	TestTrue(TEXT("Turned: the anchor stays"), Turned.Num() == 3 && Turned[0].Cell == Anchor);
	TestTrue(TEXT("Turned: right goes to bottom right"), Turned.Num() == 3 && Turned[1].Cell == FLevelCell(4, -1, 1));
	TestTrue(TEXT("Turned: top right goes to right"), Turned.Num() == 3 && Turned[2].Cell == FLevelCell(5, -2, 1));
	return true;
}

#endif
