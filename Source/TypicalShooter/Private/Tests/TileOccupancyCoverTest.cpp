// Cover is the last tile of a level: it stands only on cells no other tile took and takes every cell it touches
// (TileOccupancy R3).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Rooms/LevelCellOccupancy.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "HhGridFunctions.h"
#include "LevelRoomsTestFixture.h"

namespace TileOccupancyCoverTest
{
	/** Share of pillars with a pillar in a neighbouring cell (a chain, TileOccupancy R3a). */
	double MeasurePillarChains(const FLevelRoomsParams& Params)
	{
		int32 Pillars = 0;
		int32 Chained = 0;
		for (int32 Seed = 1; Seed <= 20; ++Seed)
		{
			FLevelRoomLayout Layout;
			if (!LevelRoomsTest::GenerateWithCover(Params, Seed, 10, Layout))
			{
				continue;
			}
			for (const FLevelCoverSpot& Spot : Layout.Covers)
			{
				++Pillars;
				Chained += Layout.Covers.ContainsByPredicate([&Spot](const FLevelCoverSpot& Other)
				{
					return Other.Cell.Layer == Spot.Cell.Layer && UHhGridFunctions::GetHexDistance(Other.Cell.Hex, Spot.Cell.Hex) == 1;
				}) ? 1 : 0;
			}
		}
		return Pillars ? double(Chained) / Pillars : 0.0;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileOccupancyCoverTest, "TypicalShooter.TileOccupancy.CoverAvoidsClaimed", LevelRoomsTest::Flags)
bool FTileOccupancyCoverTest::RunTest(const FString& Parameters)
{
	const FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	int32 Covers = 0;
	int32 Claimed = 0;
	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRooms::Generate(Params, Seed, 10, Layout))
		{
			continue;
		}
		TestTrue(FString::Printf(TEXT("Seed %d: the generator places no cover (the builder does)"), Seed), Layout.Covers.IsEmpty());

		// Every other cell of each arena already taken by a point tile.
		FLevelCellOccupancy Occupancy = LevelCellOccupancy::ClaimStructure(Layout);
		for (const FLevelBlock& Block : Layout.Blocks)
		{
			for (int32 Index = 0; Block.IsArena() && Index < Block.Cells.Num(); Index += 2)
			{
				Claimed += Occupancy.Claim({Block.Cells[Index]}, ELevelTileRole::SpawnPoint) ? 1 : 0;
			}
		}
		const TSet<FLevelCell> Before = Occupancy.GetCells();
		LevelRooms::PlaceCover(Layout, Params.Cover, Occupancy);
		TSet<FLevelCell> Touched;
		for (const FLevelCoverSpot& Spot : Layout.Covers)
		{
			const FString Where = FString::Printf(TEXT("Seed %d, cover at %s"), Seed, *Spot.Cell.ToString());
			for (const FLevelCell& Cell : LevelRooms::GetCoverCells(Spot))
			{
				TestFalse(Where + TEXT(": on no cell taken before"), Before.Contains(Cell));
				TestFalse(Where + TEXT(": on no cell of another cover"), Touched.Contains(Cell));
				Touched.Add(Cell);
				const ELevelTileRole Role = Spot.IsPillar() ? ELevelTileRole::Pillar : ELevelTileRole::Cover;
				TestTrue(Where + TEXT(": its cells are taken by it"), Occupancy.GetRole(Cell) == TOptional<ELevelTileRole>(Role));
			}
		}
		Covers += Layout.Covers.Num();
	}
	AddInfo(FString::Printf(TEXT("%d cover pieces next to %d taken cells"), Covers, Claimed));
	TestTrue(TEXT("Cover still fits between the taken cells"), Covers > 20);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileOccupancyPillarChainsTest, "TypicalShooter.TileOccupancy.PillarsInChains", LevelRoomsTest::Flags)
bool FTileOccupancyPillarChainsTest::RunTest(const FString& Parameters)
{
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	Params.Cover.FullWeight = Params.Cover.HalfWeight = Params.Cover.DestructibleFullWeight = Params.Cover.DestructibleHalfWeight = 0.f;
	Params.Cover.CornerWeight = 0.f;
	Params.Cover.PerCell = Params.Cover.MinPerCell = 0.25f;
	FLevelRoomsParams Plain = Params;
	Plain.Cover.ChainWeight = 0.f;
	const double Chained = TileOccupancyCoverTest::MeasurePillarChains(Params);
	const double Random = TileOccupancyCoverTest::MeasurePillarChains(Plain);
	AddInfo(FString::Printf(TEXT("Pillars in chains: %.2f with the chain weight, %.2f without"), Chained, Random));
	TestTrue(TEXT("The chain weight draws pillars into chains too"), Chained >= Random + 0.05);
	return true;
}

#endif
