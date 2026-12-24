// Placing multi-tile structures in a generated level (CoreEditor R5): arenas and corridors, chance and limit per block,
// only on free floor (not ramps, stairs, doors or cells already taken), the block stays walkable and keeps its free cells.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Algo/AllOf.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelRoomStructures.h"
#include "LevelGen/Tiles/LevelStructureTileActor.h"
#include "LevelRoomsTestFixture.h"

namespace StructureTilesPlaceTest
{
	/** Emitter, a Free cell for the beam, catcher. */
	ALevelStructureTileActor* MakeLaser()
	{
		using ERole = ELevelTileCellRole;
		ALevelStructureTileActor* Structure = NewObject<ALevelStructureTileActor>();
		Structure->Cells = {{FHhAxialCoord(0, 0), ERole::Solid}, {FHhAxialCoord(1, 0), ERole::Free}, {FHhAxialCoord(2, 0), ERole::Solid}};
		return Structure;
	}

	TArray<TArray<FLevelCoreCandidate>> GetCandidates(const FLevelRoomLayout& Layout)
	{
		TArray<TArray<FLevelCoreCandidate>> Result;
		for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
		{
			Result.Add({{0, 1.f}});
		}
		return Result;
	}

	/** Cells taken before the structures: each arena's first cell, as a core would take it. */
	FLevelStructureSpace MakeSpace(const FLevelRoomLayout& Layout)
	{
		FLevelStructureSpace Space;
		Space.KeepFree.Init(2, Layout.Blocks.Num());
		for (const FLevelBlock& Block : Layout.Blocks)
		{
			if (Block.IsArena() && !Block.Cells.IsEmpty())
			{
				Space.Taken.Add(Block.Cells[0]);
				Space.Blocked.Add(Block.Cells[0]);
			}
		}
		return Space;
	}

	FLevelStructureChances MakeChances(const float Chance, const int32 Max)
	{
		FLevelStructureChances Chances;
		Chances.Arena = Chance;
		Chances.Corridor = Chance;
		Chances.MaxPerArena = Max;
		Chances.MaxPerCorridor = Max;
		return Chances;
	}

	bool IsSame(const TArray<FLevelStructurePlacement>& A, const TArray<FLevelStructurePlacement>& B)
	{
		if (A.Num() != B.Num())
		{
			return false;
		}
		for (int32 Index = 0; Index < A.Num(); ++Index)
		{
			if (A[Index].Block != B[Index].Block || !(A[Index].Anchor == B[Index].Anchor) || A[Index].Rotation != B[Index].Rotation)
			{
				return false;
			}
		}
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStructureTilesPlaceTest, "TypicalShooter.StructureTiles.Place", LevelRoomsTest::Flags)
bool FStructureTilesPlaceTest::RunTest(const FString& Parameters)
{
	using namespace StructureTilesPlaceTest;
	const TArray<const ALevelStructureTileActor*> Structures = {MakeLaser()};
	int32 InArenas = 0;
	int32 Doubled = 0;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!TestTrue(FString::Printf(TEXT("Seed %d generates"), Seed), LevelRooms::Generate(LevelRoomsTest::MakeParams(), Seed, 10, Layout)))
		{
			continue;
		}
		const FLevelStructureSpace Space = MakeSpace(Layout);
		const TArray<FLevelStructurePlacement> Placed = LevelRoomStructures::Place(Layout, Structures, GetCandidates(Layout), Space, MakeChances(1.f, 2), Seed);
		TestTrue(TEXT("The same seed places the same"), IsSame(Placed, LevelRoomStructures::Place(Layout, Structures, GetCandidates(Layout), Space, MakeChances(1.f, 2), Seed)));
		TestTrue(TEXT("No chance, no structures"), LevelRoomStructures::Place(Layout, Structures, GetCandidates(Layout), Space, MakeChances(0.f, 2), Seed).IsEmpty());

		TMap<int32, int32> PerBlock;
		TMap<int32, TSet<FLevelCell>> BlockedBy;
		TSet<FLevelCell> Taken = Space.Taken;
		for (const FLevelStructurePlacement& Placement : Placed)
		{
			const FString What = FString::Printf(TEXT("Seed %d block %d"), Seed, Placement.Block);
			const FLevelBlock& Block = Layout.Blocks[Placement.Block];
			TestTrue(What + TEXT(": in an arena or a corridor"), Block.IsArena() || Block.IsCorridor());
			InArenas += Block.IsArena() ? 1 : 0;
			Doubled += ++PerBlock.FindOrAdd(Placement.Block) == 2 ? 1 : 0;
			TestTrue(What + TEXT(": at most two"), PerBlock[Placement.Block] <= 2);
			const TArray<FLevelPlacedTileCell> Expected = Structures[Placement.Structure]->GetPlacedCells(Placement.Anchor, Placement.Rotation);
			TestTrue(What + TEXT(": the template at its place"), Placement.Cells.Num() == Expected.Num()
				&& Algo::AllOf(Expected, [&](const FLevelPlacedTileCell& Cell) { return Placement.Cells.ContainsByPredicate([&](const FLevelPlacedTileCell& Other) { return Other.Cell == Cell.Cell && Other.Role == Cell.Role; }); }));
			for (const FLevelPlacedTileCell& Cell : Placement.Cells)
			{
				TestTrue(What + TEXT(": every cell in the block, off ramps and stairs"), Layout.GetBlockAt(Cell.Cell) == Placement.Block
					&& !Layout.IsRampCell(Cell.Cell) && !Layout.IsStairCell(Cell.Cell));
				if (Cell.Role != ELevelTileCellRole::Free)
				{
					TestFalse(What + TEXT(": taken cells off doors"), Layout.HasDoorAt(Cell.Cell));
					TestFalse(What + TEXT(": taken cells free before"), Taken.Contains(Cell.Cell));
					Taken.Add(Cell.Cell);
				}
			}
			BlockedBy.FindOrAdd(Placement.Block).Append(Placement.GetBlockingCells());
		}
		for (const TPair<int32, TSet<FLevelCell>>& Pair : BlockedBy)
		{
			TSet<FLevelCell> Blocked = Pair.Value;
			Blocked.Append(Space.Blocked);
			TestTrue(FString::Printf(TEXT("Seed %d block %d stays walkable"), Seed, Pair.Key), LevelRooms::IsArenaWalkable(Layout, Pair.Key, Blocked));
			const int32 Free = Layout.Blocks[Pair.Key].Cells.FilterByPredicate([&](const FLevelCell& Cell)
			{
				return !Taken.Contains(Cell) && !Layout.IsRampCell(Cell) && !Layout.IsStairCell(Cell);
			}).Num();
			TestTrue(FString::Printf(TEXT("Seed %d block %d keeps two free cells"), Seed, Pair.Key), Free >= 2);
		}
	}
	TestTrue(TEXT("Arenas get structures"), InArenas > 0);
	TestTrue(TEXT("Some block takes two"), Doubled > 0);
	return true;
}

#endif
