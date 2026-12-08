// Tests for the outline of a corridor cell: unused hex corners cut off by chamfer walls (LevelStructures R1).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Hex/HexFaces.h"
#include "LevelGen/Rooms/LevelCorridorOutline.h"

namespace LevelRoomsCorridorOutlineTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	int32 Mask(std::initializer_list<int32> Faces)
	{
		int32 Result = 0;
		for (const int32 Face : Faces)
		{
			Result |= 1 << Face;
		}
		return Result;
	}

	/** Distance from the cell centre to the chamfer's line. */
	double CenterDistance(const FLevelChamfer& Chamfer)
	{
		const FVector2D Along = (Chamfer.End - Chamfer.Start).GetSafeNormal();
		return FMath::Abs(FVector2D::CrossProduct(Along, -Chamfer.Start));
	}

	/** Middle of a face (circumradius 1: the apothem is sqrt(3) / 2). */
	FVector2D FaceMiddle(const int32 Face)
	{
		const double Yaw = FMath::DegreesToRadians(60.0 * Face);
		return FVector2D(FMath::Cos(Yaw), FMath::Sin(Yaw)) * (UE_SQRT_3 / 2.0);
	}

	/** Every open face's middle lies on the walkable (left) side of every chamfer. */
	bool OpenFacesInside(const TArray<FLevelChamfer>& Chamfers, const int32 OpenMask)
	{
		for (const FLevelChamfer& Chamfer : Chamfers)
		{
			for (int32 Face = 0; Face < HexFaces::Num; ++Face)
			{
				if ((OpenMask & (1 << Face)) && FVector2D::CrossProduct(Chamfer.End - Chamfer.Start, FaceMiddle(Face) - Chamfer.Start) < -1e-6)
				{
					return false;
				}
			}
		}
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsCorridorOutlineTest, "TypicalShooter.LevelRooms.CorridorOutline", LevelRoomsCorridorOutlineTest::Flags)
bool FLevelRoomsCorridorOutlineTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsCorridorOutlineTest;
	TestTrue(TEXT("Face 0 lies between corners 5 and 0"),
		((LevelCorridorOutline::GetCorner(5) + LevelCorridorOutline::GetCorner(0)) / 2.0).Equals(FaceMiddle(0), 1e-6));
	TestTrue(TEXT("No open face: no chamfers"), LevelCorridorOutline::GetChamfers(0).IsEmpty());
	TestTrue(TEXT("All faces open: no chamfers"), LevelCorridorOutline::GetChamfers(HexFaces::AllFaces).IsEmpty());

	const TArray<FLevelChamfer> Straight = LevelCorridorOutline::GetChamfers(Mask({0, 3}));
	TestEqual(TEXT("Straight: two chamfers"), Straight.Num(), 2);
	for (const FLevelChamfer& Chamfer : Straight)
	{
		TestEqual(TEXT("Straight: chamfer is a chord over two hex sides"), (Chamfer.End - Chamfer.Start).Size(), static_cast<double>(UE_SQRT_3), 1e-4);
		TestEqual(TEXT("Straight: the strip is one face wide"), CenterDistance(Chamfer), 0.5, 1e-4);
	}

	const TArray<FLevelChamfer> Bend = LevelCorridorOutline::GetChamfers(Mask({0, 2}));
	TestEqual(TEXT("60 degree bend: one chamfer"), Bend.Num(), 1);
	TestEqual(TEXT("60 degree bend: the chamfer goes through the centre"), Bend.Num() == 1 ? CenterDistance(Bend[0]) : -1.0, 0.0, 1e-4);

	TestEqual(TEXT("Side door: one chamfer opposite it"), LevelCorridorOutline::GetChamfers(Mask({0, 1, 3})).Num(), 1);
	TestEqual(TEXT("Adjacent faces: one chamfer"), LevelCorridorOutline::GetChamfers(Mask({0, 1})).Num(), 1);
	TestEqual(TEXT("Three faces apart: no chamfer"), LevelCorridorOutline::GetChamfers(Mask({0, 2, 4})).Num(), 0);

	const TArray<FLevelChamfer> DeadEnd = LevelCorridorOutline::GetChamfers(Mask({0}));
	TestEqual(TEXT("Dead end: three walls around a strip to the centre"), DeadEnd.Num(), 3);
	TestTrue(TEXT("Dead end: the cell centre is on the strip's end wall"),
		DeadEnd.ContainsByPredicate([](const FLevelChamfer& Chamfer) { return CenterDistance(Chamfer) < 1e-4; }));

	for (int32 OpenMask = 1; OpenMask < HexFaces::AllFaces; ++OpenMask)
	{
		const TArray<FLevelChamfer> Chamfers = LevelCorridorOutline::GetChamfers(OpenMask);
		TestTrue(FString::Printf(TEXT("Mask %d: open faces on the walkable side"), OpenMask), OpenFacesInside(Chamfers, OpenMask));
		for (const FLevelChamfer& Chamfer : Chamfers)
		{
			TestTrue(FString::Printf(TEXT("Mask %d: chamfer inside the cell"), OpenMask), Chamfer.Start.Size() <= 1.0 + 1e-6 && Chamfer.End.Size() <= 1.0 + 1e-6);
		}
		const TArray<FLevelChamfer> Rotated = LevelCorridorOutline::GetChamfers(HexFaces::RotateMask(OpenMask, 1));
		TestEqual(FString::Printf(TEXT("Mask %d: rotating the faces keeps the chamfer count"), OpenMask), Rotated.Num(), Chamfers.Num());
	}
	return true;
}

#endif
