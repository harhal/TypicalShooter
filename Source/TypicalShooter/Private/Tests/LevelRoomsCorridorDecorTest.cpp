// Tests for wall decor in cut corridor corners: picking chamfers for niches, their sizes and splitting the chamfers
// (LevelStructures R1a, D5, D6).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Algo/Compare.h"
#include "LevelRoomsTestFixture.h"
#include "LevelGen/Rooms/LevelCorridorDecor.h"
#include "LevelGen/Rooms/LevelCorridorOutline.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelRoomsBiome.h"

namespace LevelRoomsCorridorDecorTest
{
	/** Niche sizes in cell units (hex circumradius 1). */
	FLevelCorridorDecorRoll MakeRoll(const float Share, const int32 PrefabCount)
	{
		FLevelCorridorDecorRoll Roll;
		Roll.Share = Share;
		Roll.PrefabCount = PrefabCount;
		Roll.MinWidth = 0.25;
		Roll.MaxWidth = 0.45;
		Roll.MinDepth = 0.1;
		Roll.MaxDepth = 0.3;
		Roll.WallThickness = 0.08;
		return Roll;
	}

	/** One layer chamfers (not stairs) long enough for the widest niche. */
	bool IsEligible(const FLevelRoomPiece& Piece)
	{
		return Piece.Kind == ELevelRoomPieceKind::Chamfer && Piece.Layers == 1
			&& (Piece.Chamfer.End - Piece.Chamfer.Start).Size() >= LevelCorridorDecor::GetMinLength(MakeRoll(1.f, 1));
	}

	bool SameSlots(const TArray<FLevelCorridorDecorSlot>& A, const TArray<FLevelCorridorDecorSlot>& B)
	{
		return Algo::Compare(A, B, [](const FLevelCorridorDecorSlot& X, const FLevelCorridorDecorSlot& Y)
		{
			return X.Piece == Y.Piece && X.Prefab == Y.Prefab && X.Width == Y.Width && X.Depth == Y.Depth && X.Center == Y.Center;
		});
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
	TestTrue(TEXT("Share 0: no decor"), LevelCorridorDecor::PickSlots(Pieces, 3, MakeRoll(0.f, 3)).IsEmpty());
	TestTrue(TEXT("No prefabs: no decor"), LevelCorridorDecor::PickSlots(Pieces, 3, MakeRoll(1.f, 0)).IsEmpty());

	const FLevelCorridorDecorRoll Roll = MakeRoll(1.f, 3);
	const TArray<FLevelCorridorDecorSlot> All = LevelCorridorDecor::PickSlots(Pieces, 3, Roll);
	TestTrue(TEXT("Share 1: most long enough one layer chamfers (the rest have no room behind)"), All.Num() * 10 >= Eligible * 8);
	TSet<double> Widths, Depths;
	bool bHalfCut = false;
	for (const FLevelCorridorDecorSlot& Slot : All)
	{
		TestTrue(TEXT("Slot on an eligible chamfer (never stairs, never short)"), Pieces.IsValidIndex(Slot.Piece) && IsEligible(Pieces[Slot.Piece]));
		TestTrue(TEXT("Prefab in range"), Slot.Prefab >= 0 && Slot.Prefab < 3);
		TestTrue(TEXT("Width in range"), Slot.Width >= Roll.MinWidth && Slot.Width <= Roll.MaxWidth);
		TestTrue(TEXT("Depth in range"), Slot.Depth >= Roll.MinDepth && Slot.Depth <= Roll.MaxDepth);
		const FLevelChamfer& Chamfer = Pieces[Slot.Piece].Chamfer;
		const double HalfOuter = Slot.Width / 2.0 + Roll.WallThickness;
		const double Room = LevelCorridorDecor::GetNicheRoom(Chamfer, HalfOuter, Slot.Center);
		TestTrue(TEXT("The niche with its walls fits into the cut corner"), Slot.Depth + Roll.WallThickness <= Room + 1e-9);
		const double Length = (Chamfer.End - Chamfer.Start).Size();
		TestTrue(TEXT("The niche lies within its chamfer"), Slot.Center * Length >= HalfOuter - 1e-9 && (1.0 - Slot.Center) * Length >= HalfOuter - 1e-9);
		bHalfCut |= Length < UE_SQRT_3 - 1e-3;
		Widths.Add(Slot.Width);
		Depths.Add(Slot.Depth);
	}
	TestTrue(TEXT("Niches of different widths and depths (D6)"), Widths.Num() > 3 && Depths.Num() > 3);
	TestTrue(TEXT("Half cuts of bends get niches too (off their middle, where the corner is deeper)"), bHalfCut);

	const TArray<FLevelCorridorDecorSlot> Some = LevelCorridorDecor::PickSlots(Pieces, 3, MakeRoll(0.5f, 3));
	TestTrue(TEXT("Share 0.5: some, not all"), Some.Num() > 0 && Some.Num() < Eligible);
	TestTrue(TEXT("Same seed: same slots"), SameSlots(LevelCorridorDecor::PickSlots(Pieces, 3, MakeRoll(0.5f, 3)), Some));
	bool bDiffers = false;
	for (int32 Seed = 4; Seed < 10 && !bDiffers; ++Seed)
	{
		bDiffers = !SameSlots(LevelCorridorDecor::PickSlots(Pieces, Seed, MakeRoll(0.5f, 3)), Some);
	}
	TestTrue(TEXT("Other seeds: other slots"), bDiffers);

	const FLevelChamfer OneCorner{LevelCorridorOutline::GetCorner(5), LevelCorridorOutline::GetCorner(1)};
	TestEqual(TEXT("Room behind a one corner cut: the corner's height"), LevelCorridorDecor::GetNicheRoom(OneCorner, 0.0), 0.5, 1e-6);
	TestEqual(TEXT("Room behind a one corner cut narrows with the width"), LevelCorridorDecor::GetNicheRoom(OneCorner, 0.2),
		0.5 - 0.2 / UE_SQRT_3, 1e-6);
	TestTrue(TEXT("Decor in most chamfers by default (D5)"), FLevelRoomsBiome().CorridorDecorShare >= 0.6f);

	const FLevelChamfer Chamfer{FVector2D(0.0, -1.0), FVector2D(0.0, 1.0)};
	const TArray<FLevelChamfer> Parts = LevelCorridorDecor::SplitAroundNiche(Chamfer, 0.5, 0.5);
	if (TestEqual(TEXT("Split: two parts"), Parts.Num(), 2))
	{
		TestTrue(TEXT("Split: from the start to the gap"), Parts[0].Start.Equals(FVector2D(0.0, -1.0)) && Parts[0].End.Equals(FVector2D(0.0, -0.25)));
		TestTrue(TEXT("Split: from the gap to the end"), Parts[1].Start.Equals(FVector2D(0.0, 0.25)) && Parts[1].End.Equals(FVector2D(0.0, 1.0)));
	}
	TestTrue(TEXT("Split wider than the chamfer: nothing left"), LevelCorridorDecor::SplitAroundNiche(Chamfer, 3.0, 0.5).IsEmpty());
	const TArray<FLevelChamfer> Off = LevelCorridorDecor::SplitAroundNiche(Chamfer, 0.5, 0.75);
	TestTrue(TEXT("Split off the middle: the gap around Center"), Off.Num() == 2 && Off[0].End.Equals(FVector2D(0.0, 0.25)) && Off[1].Start.Equals(FVector2D(0.0, 0.75)));
	return true;
}

#endif
