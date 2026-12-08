// Tests for wall decor in cut corridor corners: picking chamfers for niches and splitting them (LevelStructures R1a).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Algo/Compare.h"
#include "LevelRoomsTestFixture.h"
#include "LevelGen/Rooms/LevelCorridorDecor.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"

namespace LevelRoomsCorridorDecorTest
{
	constexpr double MinLength = 0.8;

	bool IsEligible(const FLevelRoomPiece& Piece)
	{
		return Piece.Kind == ELevelRoomPieceKind::Chamfer && Piece.Layers == 1 && (Piece.Chamfer.End - Piece.Chamfer.Start).Size() >= MinLength;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsCorridorDecorTest, "TypicalShooter.LevelRooms.CorridorDecor", LevelRoomsTest::Flags)
bool FLevelRoomsCorridorDecorTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsCorridorDecorTest;
	FLevelRoomLayout Layout;
	if (!TestTrue(TEXT("Generated"), LevelRooms::Generate(LevelRoomsTest::MakeParams(), 3, 10, Layout)))
	{
		return false;
	}
	const TArray<FLevelRoomPiece> Pieces = LevelRoomPieces::Collect(Layout);
	const int32 Eligible = Pieces.FilterByPredicate(&IsEligible).Num();
	TestTrue(TEXT("The level has chamfers for niches"), Eligible > 5);
	TestTrue(TEXT("Share 0: no decor"), LevelCorridorDecor::PickSlots(Pieces, 3, 0.f, 3, MinLength).IsEmpty());
	TestTrue(TEXT("No prefabs: no decor"), LevelCorridorDecor::PickSlots(Pieces, 3, 1.f, 0, MinLength).IsEmpty());

	const TArray<FLevelCorridorDecorSlot> All = LevelCorridorDecor::PickSlots(Pieces, 3, 1.f, 3, MinLength);
	TestEqual(TEXT("Share 1: every long enough one layer chamfer"), All.Num(), Eligible);
	for (const FLevelCorridorDecorSlot& Slot : All)
	{
		TestTrue(TEXT("Slot on an eligible chamfer (never stairs, never short)"), Pieces.IsValidIndex(Slot.Piece) && IsEligible(Pieces[Slot.Piece]));
		TestTrue(TEXT("Prefab in range"), Slot.Prefab >= 0 && Slot.Prefab < 3);
	}

	const TArray<FLevelCorridorDecorSlot> Some = LevelCorridorDecor::PickSlots(Pieces, 3, 0.5f, 3, MinLength);
	TestTrue(TEXT("Share 0.5: some, not all"), Some.Num() > 0 && Some.Num() < Eligible);
	const TArray<FLevelCorridorDecorSlot> Again = LevelCorridorDecor::PickSlots(Pieces, 3, 0.5f, 3, MinLength);
	TestTrue(TEXT("Same seed: same slots"), Again.Num() == Some.Num() && Algo::Compare(Again, Some, [](const FLevelCorridorDecorSlot& A, const FLevelCorridorDecorSlot& B)
	{
		return A.Piece == B.Piece && A.Prefab == B.Prefab;
	}));
	bool bDiffers = false;
	for (int32 Seed = 4; Seed < 10 && !bDiffers; ++Seed)
	{
		const TArray<FLevelCorridorDecorSlot> Other = LevelCorridorDecor::PickSlots(Pieces, Seed, 0.5f, 3, MinLength);
		bDiffers = Other.Num() != Some.Num() || !Algo::Compare(Other, Some, [](const FLevelCorridorDecorSlot& A, const FLevelCorridorDecorSlot& B)
		{
			return A.Piece == B.Piece && A.Prefab == B.Prefab;
		});
	}
	TestTrue(TEXT("Other seeds: other slots"), bDiffers);

	const FLevelChamfer Chamfer{FVector2D(0.0, -1.0), FVector2D(0.0, 1.0)};
	const TArray<FLevelChamfer> Parts = LevelCorridorDecor::SplitAroundNiche(Chamfer, 0.5);
	if (TestEqual(TEXT("Split: two parts"), Parts.Num(), 2))
	{
		TestTrue(TEXT("Split: from the start to the gap"), Parts[0].Start.Equals(FVector2D(0.0, -1.0)) && Parts[0].End.Equals(FVector2D(0.0, -0.25)));
		TestTrue(TEXT("Split: from the gap to the end"), Parts[1].Start.Equals(FVector2D(0.0, 0.25)) && Parts[1].End.Equals(FVector2D(0.0, 1.0)));
	}
	TestTrue(TEXT("Split wider than the chamfer: nothing left"), LevelCorridorDecor::SplitAroundNiche(Chamfer, 3.0).IsEmpty());
	return true;
}

#endif
