// Tests for how slabs are arranged on arenas (LevelStructures D8): with the arrangement weights more slabs continue a
// chain, face the arena's middle and stand near its entrances than without them. Generated arenas mostly fill every slab
// spot they have (doors, rewards and the cell limit leave few), so the order matters on roomy arenas: the test places
// slabs on one big open arena with a single door.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "HhGridFunctions.h"
#include "LevelGen/Rooms/LevelCorridorOutline.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"

namespace LevelRoomsCoverArrangementTest
{
	struct FShares
	{
		int32 Slabs = 0;
		int32 Chained = 0;
		int32 FacingMiddle = 0;
		int32 NearEntrance = 0;

		double Chain() const { return Slabs ? double(Chained) / Slabs : 0.0; }
		double Middle() const { return Slabs ? double(FacingMiddle) / Slabs : 0.0; }
		double Entrance() const { return Slabs ? double(NearEntrance) / Slabs : 0.0; }
	};

	FVector2D Flat(const FVector& Location) { return FVector2D(Location.X, Location.Y); }

	/** The two ends of a slab's face. */
	TArray<FVector2D> GetEnds(const FLevelRoomGeometry& Geometry, const FLevelCoverSpot& Spot)
	{
		const double Circumradius = Geometry.TileSize / UE_SQRT_3;
		const FVector2D Centre = Flat(Geometry.GetCellLocation(Spot.Cell));
		const int32 Face = static_cast<int32>(Spot.Dir);
		return {Centre + LevelCorridorOutline::GetCorner(Face - 1) * Circumradius, Centre + LevelCorridorOutline::GetCorner(Face) * Circumradius};
	}

	/** Arena cells next to the arena's own door cells (the first step in from a door). */
	TSet<FLevelCell> GetEntranceCells(const FLevelRoomLayout& Layout, const int32 Arena)
	{
		TSet<FLevelCell> DoorCells;
		for (const FLevelDoor& Door : Layout.Doors)
		{
			for (const FLevelCell& Cell : {Door.Cell, Door.GetOtherCell()})
			{
				if (Layout.GetBlockAt(Cell) == Arena)
				{
					DoorCells.Add(Cell);
				}
			}
		}
		TSet<FLevelCell> Near;
		for (const FLevelCell& Cell : DoorCells)
		{
			for (int32 Face = 0; Face < 6; ++Face)
			{
				const FLevelCell Next = LevelCells::GetNeighbor(Cell, LevelCells::FromIndex(Face));
				if (Layout.GetBlockAt(Next) == Arena && !DoorCells.Contains(Next))
				{
					Near.Add(Next);
				}
			}
		}
		return Near;
	}

	void Measure(const FLevelRoomLayout& Layout, const FLevelRoomGeometry& Geometry, FShares& Shares)
	{
		for (int32 Arena = 0; Arena < Layout.Blocks.Num(); ++Arena)
		{
			if (!Layout.Blocks[Arena].IsArena())
			{
				continue;
			}
			FVector2D Middle = FVector2D::ZeroVector;
			for (const FLevelCell& Cell : Layout.Blocks[Arena].Cells)
			{
				Middle += Flat(Geometry.GetCellLocation(Cell)) / Layout.Blocks[Arena].Cells.Num();
			}
			const TSet<FLevelCell> Entrance = GetEntranceCells(Layout, Arena);
			const TArray<FLevelCoverSpot> Slabs = Layout.Covers.FilterByPredicate([&](const FLevelCoverSpot& Spot)
			{
				return !Spot.IsPillar() && Layout.GetBlockAt(Spot.Cell) == Arena;
			});
			for (const FLevelCoverSpot& Slab : Slabs)
			{
				++Shares.Slabs;
				const TArray<FVector2D> Ends = GetEnds(Geometry, Slab);
				// A chain: a piece in a neighbouring cell (TileOccupancy R3a).
				const bool bChained = Slabs.ContainsByPredicate([&](const FLevelCoverSpot& Other)
				{
					return !(Other == Slab) && LevelRooms::GetCoverCells(Slab).ContainsByPredicate([&](const FLevelCell& Cell)
					{
						return LevelRooms::GetCoverCells(Other).ContainsByPredicate([&](const FLevelCell& OtherCell)
						{
							return OtherCell.Layer == Cell.Layer && UHhGridFunctions::GetHexDistance(OtherCell.Hex, Cell.Hex) == 1;
						});
					});
				});
				Shares.Chained += bChained ? 1 : 0;
				const FVector2D Across = (Flat(Geometry.GetCellLocation(LevelCells::GetNeighbor(Slab.Cell, Slab.Dir))) - Flat(Geometry.GetCellLocation(Slab.Cell))).GetSafeNormal();
				const FVector2D ToMiddle = (Middle - (Ends[0] + Ends[1]) * 0.5).GetSafeNormal();
				Shares.FacingMiddle += FMath::Abs(FVector2D::DotProduct(Across, ToMiddle)) >= 0.75 ? 1 : 0;
				const FLevelCell Other = LevelCells::GetNeighbor(Slab.Cell, Slab.Dir);
				Shares.NearEntrance += Entrance.Contains(Slab.Cell) || Entrance.Contains(Other) ? 1 : 0;
			}
		}
	}

	/** A hex arena of radius 3 (37 cells) with one corridor cell behind a door. */
	FLevelRoomLayout MakeArena(const int32 Seed)
	{
		FLevelRoomLayout Layout;
		Layout.Seed = Seed;
		Layout.Space.Radius = 5;
		Layout.Space.LayerCount = 3;
		TArray<FLevelCell> Cells;
		for (int32 Index = 0; Index < UHhGridFunctions::GetHexSpiralLength(3); ++Index)
		{
			Cells.Add(FLevelCell(UHhGridFunctions::MakeHexAxialCoordFromSpiral(Index), 1));
		}
		Layout.AddBlock(ELevelRoomKind::BigArena, Cells, 0);
		const FLevelCell Edge = Cells.Last();
		for (int32 Face = 0; Face < 6; ++Face)
		{
			const FLevelCell Out = LevelCells::GetNeighbor(Edge, LevelCells::FromIndex(Face));
			if (Layout.IsFree(Out))
			{
				Layout.AddBlock(ELevelRoomKind::Corridor, {Out}, 0);
				LevelRooms::AddDoor(Layout, Edge, LevelCells::FromIndex(Face), ELevelDoorState::Open);
				break;
			}
		}
		return Layout;
	}

	FShares MeasureSeeds(const FLevelCoverParams& Params)
	{
		const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
		FShares Shares;
		for (int32 Seed = 1; Seed <= 40; ++Seed)
		{
			FLevelRoomLayout Layout = MakeArena(Seed);
			LevelRooms::PlaceCover(Layout, Params);
			Measure(Layout, Geometry, Shares);
		}
		return Shares;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsCoverArrangementTest, "TypicalShooter.LevelRooms.Cover.Arrangement", LevelRoomsTest::Flags)
bool FLevelRoomsCoverArrangementTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsCoverArrangementTest;
	// Only slabs, few enough that the arena does not fill up.
	FLevelCoverParams Params = LevelRoomsTest::MakeParams().Cover;
	Params.PillarWeight = Params.CornerWeight = 0.f;
	Params.PerCell = Params.MinPerCell = 0.3f;
	FLevelCoverParams Plain = Params;
	Plain.ChainWeight = Plain.FacingMiddleWeight = Plain.EntranceWeight = 0.f;
	const FShares Arranged = MeasureSeeds(Params);
	const FShares Random = MeasureSeeds(Plain);
	AddInfo(FString::Printf(TEXT("Slabs %d / %d; chained %.2f / %.2f; facing the middle %.2f / %.2f; near entrances %.2f / %.2f (arranged / plain)"),
		Arranged.Slabs, Random.Slabs, Arranged.Chain(), Random.Chain(), Arranged.Middle(), Random.Middle(), Arranged.Entrance(), Random.Entrance()));
	TestTrue(TEXT("Slabs were placed"), Arranged.Slabs > 150 && Random.Slabs > 150);
	// A chain is a piece in a neighbouring cell (TileOccupancy R3a): common on a hex grid even at random.
	TestTrue(TEXT("More slabs continue a chain"), Arranged.Chain() >= Random.Chain() + 0.05);
	TestTrue(TEXT("Most slabs are in chains"), Arranged.Chain() >= 0.5);
	TestTrue(TEXT("More slabs face the arena's middle"), Arranged.Middle() >= Random.Middle() + 0.08);
	TestTrue(TEXT("More slabs stand near the entrances"), Arranged.Entrance() >= Random.Entrance() + 0.05);
	return true;
}

#endif
