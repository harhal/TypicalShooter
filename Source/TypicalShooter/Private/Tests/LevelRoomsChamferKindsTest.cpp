// Tests for the kinds of a corridor chamfer: a cut corner and a half cut, nothing in between (ChamferKinds R1).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Hex/HexFaces.h"
#include "LevelGen/Rooms/LevelCorridorOutline.h"

namespace LevelRoomsChamferKindsTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	double Length(const FLevelChamfer& Chamfer)
	{
		return (Chamfer.End - Chamfer.Start).Size();
	}

	/** The chord over the corner Corner: the cut corner's length, from the hex alone. */
	double CornerLength()
	{
		return (LevelCorridorOutline::GetCorner(2) - LevelCorridorOutline::GetCorner(0)).Size();
	}

	/** From a corner to the middle of the face one corner further on: the half cut's length. */
	double HalfLength()
	{
		const FVector2D FaceMiddle = (LevelCorridorOutline::GetCorner(1) + LevelCorridorOutline::GetCorner(2)) * 0.5;
		return (FaceMiddle - LevelCorridorOutline::GetCorner(0)).Size();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsChamferKindsTest, "TypicalShooter.LevelRooms.ChamferKinds", LevelRoomsChamferKindsTest::Flags)
bool FLevelRoomsChamferKindsTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsChamferKindsTest;
	TestTrue(TEXT("The two kinds differ in length"), !FMath::IsNearlyEqual(CornerLength(), HalfLength(), 1e-3));
	TestEqual(TEXT("The length of a cut corner"), LevelCorridorOutline::GetLength(ELevelChamferKind::Corner), CornerLength(), 1e-6);
	TestEqual(TEXT("The length of a half cut"), LevelCorridorOutline::GetLength(ELevelChamferKind::Half), HalfLength(), 1e-6);

	int32 Corners = 0;
	int32 Halves = 0;
	for (int32 OpenMask = 1; OpenMask < HexFaces::AllFaces; ++OpenMask)
	{
		for (const FLevelChamfer& Chamfer : LevelCorridorOutline::GetChamfers(OpenMask))
		{
			const bool bCorner = Chamfer.Kind == ELevelChamferKind::Corner;
			const double Expected = bCorner ? CornerLength() : HalfLength();
			TestEqual(FString::Printf(TEXT("Mask %d: the chamfer is as long as its kind"), OpenMask), Length(Chamfer), Expected, 1e-4);
			(bCorner ? Corners : Halves) += 1;
		}
	}
	TestTrue(TEXT("Some masks cut a whole corner"), Corners > 0);
	TestTrue(TEXT("Some masks cut half of one"), Halves > 0);
	return true;
}

#endif
