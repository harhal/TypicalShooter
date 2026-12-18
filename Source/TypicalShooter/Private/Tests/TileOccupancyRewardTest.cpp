// Reward point tiles before spawns, moved off cells a core took (TileOccupancy R4).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "HhGridFunctions.h"
#include "LevelGen/Rooms/LevelCellOccupancy.h"
#include "LevelGen/Rooms/LevelRoomPointTiles.h"
#include "LevelRoomsTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileOccupancyRewardTest, "TypicalShooter.TileOccupancy.RewardTileOffCore", LevelRoomsTest::Flags)
bool FTileOccupancyRewardTest::RunTest(const FString& Parameters)
{
	const FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	int32 Moved = 0;
	int32 Lost = 0;
	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRooms::Generate(Params, Seed, 10, Layout))
		{
			continue;
		}
		// A core on the cell of every reward that has one.
		FLevelCellOccupancy Occupancy = LevelCellOccupancy::ClaimStructure(Layout);
		TSet<FLevelCell> Cores;
		for (const FLevelRewardSpot& Spot : Layout.Rewards)
		{
			if (Spot.Kind != ELevelRewardKind::Elevator && Occupancy.Claim({Spot.Cell}, ELevelTileRole::Core))
			{
				Cores.Add(Spot.Cell);
			}
		}
		const FLevelCellOccupancy Before = Occupancy;
		const TArray<FLevelRewardTile> Tiles = LevelRoomPointTiles::PlaceRewardTiles(Layout, {}, Occupancy);
		TSet<FLevelCell> Used;
		for (const FLevelRewardTile& Tile : Tiles)
		{
			const FLevelRewardSpot& Spot = Layout.Rewards[Tile.Reward];
			const FString Where = FString::Printf(TEXT("Seed %d reward %d"), Seed, Tile.Reward);
			TestTrue(Where + TEXT(": on a cell free before"), Before.IsFree(Tile.Cell));
			TestEqual(Where + TEXT(": in the reward's block"), Layout.GetBlockAt(Tile.Cell), Layout.GetBlockAt(Spot.Cell));
			TestFalse(Where + TEXT(": one tile per cell"), Used.Contains(Tile.Cell));
			Used.Add(Tile.Cell);
			TestTrue(Where + TEXT(": its cell is taken by it"), Occupancy.GetRole(Tile.Cell) == TOptional<ELevelTileRole>(ELevelTileRole::RewardPoint));
			// The nearest cell free before, unless another tile took it.
			const int32 Distance = UHhGridFunctions::GetHexDistance(Tile.Cell.Hex, Spot.Cell.Hex) + FMath::Abs(Tile.Cell.Layer - Spot.Cell.Layer);
			for (const FLevelCell& Cell : Layout.Blocks[Layout.GetBlockAt(Spot.Cell)].Cells)
			{
				const int32 Other = UHhGridFunctions::GetHexDistance(Cell.Hex, Spot.Cell.Hex) + FMath::Abs(Cell.Layer - Spot.Cell.Layer);
				TestTrue(Where + TEXT(": the nearest free cell"), Other >= Distance || !Before.IsFree(Cell) || Used.Contains(Cell)
					|| Tiles.ContainsByPredicate([&Cell](const FLevelRewardTile& Found) { return Found.Cell == Cell; }));
			}
			Moved += Tile.Cell != Spot.Cell ? 1 : 0;
		}
		Lost += Cores.Num() - Tiles.Num();
	}
	AddInfo(FString::Printf(TEXT("%d reward tiles moved off a core, %d without a free cell in their room"), Moved, Lost));
	TestTrue(TEXT("Tiles were moved"), Moved > 10);
	return true;
}

#endif
