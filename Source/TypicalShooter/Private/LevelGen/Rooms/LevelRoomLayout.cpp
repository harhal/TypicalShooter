#include "LevelGen/Rooms/LevelRoomLayout.h"

#include "LevelGen/Rooms/LevelRoomShapes.h"

int32 FLevelRoomLayout::GetBlockAt(const FLevelCell& Cell) const
{
	const int32* Block = CellBlocks.Find(Cell);
	return Block ? *Block : INDEX_NONE;
}

int32 FLevelRoomLayout::GetAirBlockAt(const FLevelCell& Cell) const
{
	const int32* Block = AirBlocks.Find(Cell);
	return Block ? *Block : INDEX_NONE;
}

void FLevelRoomLayout::AddAir(const int32 Block, const TArray<FLevelCell>& Cells)
{
	for (const FLevelCell& Cell : Cells)
	{
		if (IsFree(Cell))
		{
			Blocks[Block].Air.Add(Cell);
			AirBlocks.Add(Cell, Block);
		}
	}
}

void FLevelRoomLayout::AddCells(const int32 Block, const TArray<FLevelCell>& Cells)
{
	for (const FLevelCell& Cell : Cells)
	{
		if (IsFree(Cell))
		{
			Blocks[Block].Cells.Add(Cell);
			CellBlocks.Add(Cell, Block);
		}
	}
}

bool FLevelRoomLayout::IsRampCell(const FLevelCell& Cell) const
{
	const int32 Block = GetBlockAt(Cell);
	return Block != INDEX_NONE && Blocks[Block].Ramps.ContainsByPredicate([&Cell](const FLevelRamp& Ramp) { return Ramp.Cell == Cell; });
}

int32 FLevelRoomLayout::AddBlock(const ELevelRoomKind Kind, const TArray<FLevelCell>& Cells, const int32 Zone)
{
	const int32 Id = Blocks.Num();
	FLevelBlock& Block = Blocks.AddDefaulted_GetRef();
	Block.Kind = Kind;
	Block.Cells = Cells;
	Block.Zone = Zone;
	for (const FLevelCell& Cell : Cells)
	{
		CellBlocks.Add(Cell, Id);
	}
	return Id;
}

void FLevelRoomLayout::RemoveLastBlock()
{
	if (!Blocks.IsEmpty())
	{
		RemoveBlocks({Blocks.Num() - 1});
	}
}

void FLevelRoomLayout::RemoveBlocks(const TArray<int32>& BlockIds)
{
	TArray<int32> NewIds;
	NewIds.Init(INDEX_NONE, Blocks.Num());
	TArray<FLevelBlock> Kept;
	for (int32 Id = 0; Id < Blocks.Num(); ++Id)
	{
		if (!BlockIds.Contains(Id))
		{
			NewIds[Id] = Kept.Add(Blocks[Id]);
		}
	}
	auto Remap = [&NewIds](const int32 Id) { return NewIds.IsValidIndex(Id) ? NewIds[Id] : INDEX_NONE; };
	Doors.RemoveAll([&Remap](const FLevelDoor& Door) { return Remap(Door.BlockA) == INDEX_NONE || Remap(Door.BlockB) == INDEX_NONE; });
	for (FLevelDoor& Door : Doors)
	{
		Door.BlockA = Remap(Door.BlockA);
		Door.BlockB = Remap(Door.BlockB);
	}
	CellBlocks.Reset();
	AirBlocks.Reset();
	for (int32 Id = 0; Id < Kept.Num(); ++Id)
	{
		Kept[Id].Owner = Remap(Kept[Id].Owner);
		for (const FLevelCell& Cell : Kept[Id].Cells)
		{
			CellBlocks.Add(Cell, Id);
		}
		for (const FLevelCell& Cell : Kept[Id].Air)
		{
			AirBlocks.Add(Cell, Id);
		}
	}
	Blocks = MoveTemp(Kept);
	Entrance = Remap(Entrance);
	MainExit = Remap(MainExit);
	BossArena = Remap(BossArena);
	for (int32& Arena : BigArenas)
	{
		Arena = Remap(Arena);
	}
	BigArenas.Remove(INDEX_NONE);
	for (int32& Block : MainRoute)
	{
		Block = Remap(Block);
	}
	MainRoute.Remove(INDEX_NONE);
	for (FLevelMechanismSpot& Mechanism : Mechanisms)
	{
		Mechanism.Elevator = Remap(Mechanism.Elevator);
	}
}

bool FLevelRoomLayout::IsStairCell(const FLevelCell& Cell) const
{
	return Doors.ContainsByPredicate([&Cell](const FLevelDoor& Door)
	{
		return LevelCells::IsVertical(Door.Dir) && (Door.Cell == Cell || Door.GetOtherCell() == Cell);
	});
}

FLevelCell FLevelRoomLayout::GetElevatorCell(const int32 Block) const
{
	const TArray<int32> BlockDoors = GetDoorsOf(Block);
	if (!BlockDoors.IsEmpty())
	{
		const FLevelDoor& Door = Doors[BlockDoors[0]];
		return Door.BlockA == Block ? Door.Cell : Door.GetOtherCell();
	}
	return Blocks.IsValidIndex(Block) && !Blocks[Block].Cells.IsEmpty() ? Blocks[Block].Cells[0] : FLevelCell();
}

bool FLevelRoomLayout::HasDoorAt(const FLevelCell& Cell) const
{
	return Doors.ContainsByPredicate([&Cell](const FLevelDoor& Door) { return Door.Cell == Cell || Door.GetOtherCell() == Cell; });
}

TArray<ELevelCellDir> FLevelRoomLayout::GetInnerFaces(const FLevelCell& Cell) const
{
	TArray<ELevelCellDir> Faces;
	const int32 Block = GetBlockAt(Cell);
	for (int32 Dir = 0; Dir < HexFaces::Num && Block != INDEX_NONE; ++Dir)
	{
		if (GetBlockAt(LevelCells::GetNeighbor(Cell, LevelCells::FromIndex(Dir))) == Block)
		{
			Faces.Add(LevelCells::FromIndex(Dir));
		}
	}
	return Faces;
}

int32 FLevelRoomLayout::FindDoor(const int32 BlockA, const int32 BlockB) const
{
	int32 Found = INDEX_NONE;
	for (int32 Index = 0; Index < Doors.Num(); ++Index)
	{
		const FLevelDoor& Door = Doors[Index];
		if (Door.Joins(BlockA) && Door.GetOtherBlock(BlockA) == BlockB && (Found == INDEX_NONE || Door.IsConnection()))
		{
			Found = Index;
		}
	}
	return Found;
}

TArray<int32> FLevelRoomLayout::GetDoorsOf(const int32 Block) const
{
	TArray<int32> Result;
	for (int32 Index = 0; Index < Doors.Num(); ++Index)
	{
		if (Doors[Index].Joins(Block))
		{
			Result.Add(Index);
		}
	}
	return Result;
}

TArray<int32> FLevelRoomLayout::GetLinkedBlocks(const int32 Block) const
{
	TArray<int32> Result;
	for (const FLevelDoor& Door : Doors)
	{
		if (Door.Joins(Block) && Door.IsConnection())
		{
			Result.AddUnique(Door.GetOtherBlock(Block));
		}
	}
	return Result;
}

namespace LevelRoomLayoutImpl
{
	struct FDoorSpot
	{
		FLevelCell Cell;
		ELevelCellDir Dir;
	};

	TArray<FDoorSpot> FindDoorSpots(const FLevelRoomLayout& Layout, const int32 Anchor, const ELevelAttachDirs Dirs, FRandomStream& Random,
		const int32 OnlyFace, const int32 OnlyLayer)
	{
		TArray<FDoorSpot> Spots;
		const int32 FirstDir = Dirs == ELevelAttachDirs::Vertical ? HexFaces::Num : 0;
		const int32 NumDirs = Dirs == ELevelAttachDirs::Faces ? HexFaces::Num : LevelCells::NumDirs;
		for (const FLevelCell& Cell : Layout.Blocks[Anchor].Cells)
		{
			if (Layout.IsStairCell(Cell) || Layout.IsRampCell(Cell) || (OnlyLayer != INDEX_NONE && Cell.Layer != OnlyLayer))
			{
				continue;
			}
			for (int32 Dir = FirstDir; Dir < NumDirs; ++Dir)
			{
				if ((OnlyFace == INDEX_NONE || Dir == OnlyFace) && Layout.IsFree(LevelCells::GetNeighbor(Cell, LevelCells::FromIndex(Dir))))
				{
					Spots.Add({Cell, LevelCells::FromIndex(Dir)});
				}
			}
		}
		for (int32 Index = Spots.Num() - 1; Index > 0; --Index)
		{
			Spots.Swap(Index, Random.RandRange(0, Index));
		}
		return Spots;
	}

	/**
	 * For stairs from Cell: the face the new corridor's second cell must lie in (opposite Cell's corridor neighbour, or
	 * any = 0..5 random when it has none); INDEX_NONE if Cell cannot start stairs (it has doors or two neighbours).
	 */
	int32 FindStairsDir(const FLevelRoomLayout& Layout, const FLevelCell& Cell, FRandomStream& Random)
	{
		const TArray<ELevelCellDir> Inner = Layout.GetInnerFaces(Cell);
		if (Layout.HasDoorAt(Cell) || Inner.Num() > 1)
		{
			return INDEX_NONE;
		}
		return Inner.IsEmpty() ? Random.RandRange(0, HexFaces::Num - 1) : static_cast<int32>(LevelCells::Opposite(Inner[0]));
	}

	TArray<FLevelCell> GrowShape(const FLevelRoomLayout& Layout, const FLevelCell& Seed, const ELevelRoomKind Kind, const int32 TargetSize,
		const int32 FirstDir, FRandomStream& Random)
	{
		auto IsFree = [&Layout](const FLevelCell& Cell) { return Layout.IsFree(Cell); };
		return Kind == ELevelRoomKind::Corridor
			? LevelRoomShapes::GrowCorridor(Seed, TargetSize, IsFree, Random, Layout.CorridorStraightChance, FirstDir)
			: LevelRoomShapes::GrowRoom(Seed, TargetSize, Kind == ELevelRoomKind::BigArena || Kind == ELevelRoomKind::BossArena, IsFree, Random);
	}
}

namespace LevelRooms
{
	bool CanConnect(const FLevelBlock& A, const FLevelBlock& B, const ELevelCellDir Dir)
	{
		if (LevelCells::IsVertical(Dir))
		{
			return A.IsCorridor() && B.IsCorridor();
		}
		return A.IsCorridor() || B.IsCorridor() || A.IsArenaDeadEnd() || B.IsArenaDeadEnd();
	}

	int32 AddDoor(FLevelRoomLayout& Layout, const FLevelCell& Cell, const ELevelCellDir Dir, const ELevelDoorState State)
	{
		const int32 BlockA = Layout.GetBlockAt(Cell);
		const int32 BlockB = Layout.GetBlockAt(LevelCells::GetNeighbor(Cell, Dir));
		if (BlockA == INDEX_NONE || BlockB == INDEX_NONE || BlockA == BlockB)
		{
			return INDEX_NONE;
		}
		const bool bBroken = State == ELevelDoorState::Broken;
		const int32 Existing = Layout.FindDoor(BlockA, BlockB);
		const bool bPairTaken = Existing != INDEX_NONE && (bBroken || Layout.Doors[Existing].IsConnection());
		// No door on stairs or on a two layer arena's ramp (LevelGenerationRules A5).
		const FLevelCell Other = LevelCells::GetNeighbor(Cell, Dir);
		const bool bOnStairs = !LevelCells::IsVertical(Dir)
			&& (Layout.IsStairCell(Cell) || Layout.IsStairCell(Other) || Layout.IsRampCell(Cell) || Layout.IsRampCell(Other));
		if (bPairTaken || bOnStairs || (!bBroken && !Layout.bFinale && !CanConnect(Layout.Blocks[BlockA], Layout.Blocks[BlockB], Dir)) || (bBroken && LevelCells::IsVertical(Dir)))
		{
			return INDEX_NONE;
		}
		return Layout.Doors.Add({Cell, Dir, BlockA, BlockB, State});
	}

	int32 AttachBlock(FLevelRoomLayout& Layout, const int32 Anchor, const ELevelRoomKind Kind, const int32 MinSize, const int32 TargetSize,
		const int32 Zone, const ELevelDoorState State, const ELevelAttachDirs Dirs, FRandomStream& Random, const int32 OnlyFace, const int32 OnlyLayer)
	{
		using namespace LevelRoomLayoutImpl;
		FLevelBlock Probe;
		Probe.Kind = Kind;
		for (const FDoorSpot& Spot : FindDoorSpots(Layout, Anchor, Dirs, Random, OnlyFace, OnlyLayer))
		{
			if (!Layout.bFinale && !CanConnect(Layout.Blocks[Anchor], Probe, Spot.Dir))
			{
				continue;
			}
			const bool bStairs = LevelCells::IsVertical(Spot.Dir);
			const int32 StairsDir = bStairs ? FindStairsDir(Layout, Spot.Cell, Random) : INDEX_NONE;
			if (bStairs && StairsDir == INDEX_NONE)
			{
				continue;
			}
			const TArray<FLevelCell> Cells = GrowShape(Layout, LevelCells::GetNeighbor(Spot.Cell, Spot.Dir), Kind, TargetSize, StairsDir, Random);
			// Stairs lead somewhere: a cell more than the one they arrive in.
			if (Cells.Num() < MinSize || (bStairs && Cells.Num() <= 1))
			{
				continue;
			}
			const int32 Block = Layout.AddBlock(Kind, Cells, Zone);
			if (AddDoor(Layout, Spot.Cell, Spot.Dir, State) != INDEX_NONE)
			{
				return Block;
			}
			Layout.RemoveLastBlock();
		}
		return INDEX_NONE;
	}
}
