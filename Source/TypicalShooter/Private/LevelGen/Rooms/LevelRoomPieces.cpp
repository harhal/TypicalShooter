#include "LevelGen/Rooms/LevelRoomPieces.h"

#include "LevelGen/Rooms/LevelRoomTwoLayerArenas.h"

namespace LevelRoomPiecesImpl
{
	/** Horizontal door on the face of Cell through Dir, from either side; INDEX_NONE if none. */
	int32 FindFaceDoor(const FLevelRoomLayout& Layout, const FLevelCell& Cell, const ELevelCellDir Dir)
	{
		const FLevelCell Other = LevelCells::GetNeighbor(Cell, Dir);
		return Layout.Doors.IndexOfByPredicate([&](const FLevelDoor& Door)
		{
			return !LevelCells::IsVertical(Door.Dir) && ((Door.Cell == Cell && Door.Dir == Dir) || (Door.Cell == Other && Door.GetOtherCell() == Cell));
		});
	}

	/** Overlook faces of Cell (LevelStructures R12): bit F = face F. */
	int32 GetOverlookFaces(const FLevelRoomLayout& Layout, const FLevelCell& Cell)
	{
		int32 Mask = 0;
		for (const FLevelOverlook& Overlook : Layout.Overlooks)
		{
			Mask |= Overlook.Cell == Cell ? 1 << static_cast<int32>(Overlook.Dir) : 0;
		}
		return Mask;
	}

	/** Walls of a tall room's air cell (R11): its faces to nothing and to another room's air (listed from the lower room
	 *  id); faces to blocks are listed by the blocks. */
	void AddAirPieces(const FLevelRoomLayout& Layout, const int32 Room, const FLevelCell& Air, TArray<FLevelRoomPiece>& Pieces)
	{
		for (int32 Index = 0; Index < HexFaces::Num; ++Index)
		{
			const ELevelCellDir Dir = LevelCells::FromIndex(Index);
			const FLevelCell Next = LevelCells::GetNeighbor(Air, Dir);
			const int32 OtherAir = Layout.GetAirBlockAt(Next);
			if (Layout.GetBlockAt(Next) == INDEX_NONE && (OtherAir == INDEX_NONE || OtherAir > Room))
			{
				Pieces.Add({ELevelRoomPieceKind::Wall, Air, Dir, Layout.Blocks[Room].Kind});
			}
		}
	}

	/** Face Dir of a two layer arena's terrace Cell over the arena's own air (LevelGenerationRules A5): open at the top
	 *  of the ramp, else a railing; false if the face is not over the block's air. */
	bool AddTerraceEdge(const FLevelRoomLayout& Layout, const int32 Block, const FLevelCell& Cell, const ELevelCellDir Dir,
		TArray<FLevelRoomPiece>& Pieces)
	{
		if (Layout.Blocks[Block].Ramps.IsEmpty() || Layout.GetAirBlockAt(LevelCells::GetNeighbor(Cell, Dir)) != Block)
		{
			return false;
		}
		const bool bRampTop = Layout.Blocks[Block].Ramps.ContainsByPredicate([&](const FLevelRamp& Ramp)
		{
			return LevelRooms::GetRampTop(Ramp) == Cell && Dir == LevelCells::Opposite(Ramp.Uphill);
		});
		if (!bRampTop)
		{
			Pieces.Add({ELevelRoomPieceKind::Railing, Cell, Dir, Layout.Blocks[Block].Kind});
		}
		return true;
	}

	/** A corridor cell but a stair cell: a stripe to every face open to its corridor and to every door (R22). */
	void AddStripes(const FLevelRoomLayout& Layout, const int32 Block, const FLevelCell& Cell, TArray<FLevelRoomPiece>& Pieces)
	{
		if (Layout.Blocks[Block].Kind != ELevelRoomKind::Corridor || Layout.IsStairCell(Cell))
		{
			return;
		}
		for (int32 Index = 0; Index < HexFaces::Num; ++Index)
		{
			const ELevelCellDir Dir = LevelCells::FromIndex(Index);
			const bool bAlong = Layout.GetBlockAt(LevelCells::GetNeighbor(Cell, Dir)) == Block;
			const int32 Door = bAlong ? INDEX_NONE : FindFaceDoor(Layout, Cell, Dir);
			if (bAlong || Door != INDEX_NONE)
			{
				Pieces.Add({ELevelRoomPieceKind::Stripe, Cell, Dir, ELevelRoomKind::Corridor, Door});
			}
		}
	}

	/** Chamfers of a corridor cell with OpenMask open faces, Layers high (R1; the lower stair cell: its ramp's axis, 2, R2). */
	void AddChamfers(const FLevelCell& Cell, const int32 OpenMask, const int32 Layers, TArray<FLevelRoomPiece>& Pieces)
	{
		for (const FLevelChamfer& Chamfer : LevelCorridorOutline::GetChamfers(OpenMask))
		{
			FLevelRoomPiece Piece{ELevelRoomPieceKind::Chamfer, Cell, ELevelCellDir::Right, ELevelRoomKind::Corridor};
			Piece.Chamfer = Chamfer;
			Piece.Layers = Layers;
			Pieces.Add(Piece);
		}
	}

	void AddCellPieces(const FLevelRoomLayout& Layout, const int32 Block, const FLevelCell& Cell, TArray<FLevelRoomPiece>& Pieces)
	{
		const ELevelRoomKind Kind = Layout.Blocks[Block].Kind;
		const FLevelDoor* Stairs = Layout.Doors.FindByPredicate([&Cell](const FLevelDoor& Door)
		{
			return LevelCells::IsVertical(Door.Dir) && (Door.Cell == Cell || Door.GetOtherCell() == Cell);
		});
		const FLevelCell OtherEnd = Stairs ? (Stairs->Cell == Cell ? Stairs->GetOtherCell() : Stairs->Cell) : Cell;
		const bool bUpperStairs = Stairs && OtherEnd.Layer < Cell.Layer;
		const bool bLowerStairs = Stairs && OtherEnd.Layer > Cell.Layer;
		// An elevator shaft (LevelGenerationRules A2) has a floor only at its bottom: the cab carries pawns.
		const bool bInShaft = Layout.Blocks[Block].IsShaft() && Layout.GetBlockAt(LevelCells::GetNeighbor(Cell, ELevelCellDir::Down)) == Block;
		if (!bUpperStairs && !bInShaft)
		{
			Pieces.Add({Layout.IsGrate(Cell) ? ELevelRoomPieceKind::Grate : ELevelRoomPieceKind::Floor, Cell, ELevelCellDir::Right, Kind});
		}
		const TArray<ELevelCellDir> Inner = Layout.GetInnerFaces(Cell);
		for (const FLevelRamp& Ramp : Layout.Blocks[Block].Ramps)
		{
			if (Ramp.Cell == Cell)
			{
				Pieces.Add({ELevelRoomPieceKind::Ramp, Cell, Ramp.Uphill, Kind});
			}
		}
		// A lift shaft (R2a) is walled by the faces of both cells: no ramp, no chamfers, open above.
		const bool bLift = Stairs && Stairs->bLift;
		if (!bLift && bLowerStairs && Inner.Num() == 1)
		{
			const ELevelCellDir Uphill = LevelCells::Opposite(Inner[0]);
			Pieces.Add({ELevelRoomPieceKind::Ramp, Cell, Uphill, Kind});
			AddChamfers(Cell, (1 << static_cast<int32>(Uphill)) | (1 << static_cast<int32>(Inner[0])), 2, Pieces);
		}
		// Over a ramp the lower cell's two layer chamfers wall this cell in.
		else if (!bLift && Kind == ELevelRoomKind::Corridor && !(bUpperStairs && Layout.GetInnerFaces(OtherEnd).Num() == 1))
		{
			AddChamfers(Cell, LevelRoomPieces::GetOpenFaces(Layout, Cell) | GetOverlookFaces(Layout, Cell), 1, Pieces);
		}
		const int32 Overlooks = GetOverlookFaces(Layout, Cell);
		for (int32 Index = 0; Index < HexFaces::Num; ++Index)
		{
			const ELevelCellDir Dir = LevelCells::FromIndex(Index);
			const int32 Neighbor = Layout.GetBlockAt(LevelCells::GetNeighbor(Cell, Dir));
			// Inside the block: open. Between blocks: listed from the lower block id.
			if (Neighbor == Block || (Neighbor != INDEX_NONE && Neighbor < Block))
			{
				continue;
			}
			if (AddTerraceEdge(Layout, Block, Cell, Dir, Pieces))
			{
				continue;
			}
			const int32 Door = FindFaceDoor(Layout, Cell, Dir);
			if (Door == INDEX_NONE)
			{
				const bool bRailing = (Overlooks & (1 << Index)) != 0;
				Pieces.Add({bRailing ? ELevelRoomPieceKind::Railing : ELevelRoomPieceKind::Wall, Cell, Dir, Kind});
				continue;
			}
			const FLevelDoor& Found = Layout.Doors[Door];
			Pieces.Add({ELevelRoomPieceKind::Doorway, Found.Cell, Found.Dir, Layout.Blocks[Found.BlockA].Kind, Door});
		}
	}
}

namespace LevelRoomPieces
{
	int32 GetOpenFaces(const FLevelRoomLayout& Layout, const FLevelCell& Cell)
	{
		const int32 Block = Layout.GetBlockAt(Cell);
		int32 Mask = 0;
		for (int32 Index = 0; Index < HexFaces::Num; ++Index)
		{
			const ELevelCellDir Dir = LevelCells::FromIndex(Index);
			const bool bOpen = Layout.GetBlockAt(LevelCells::GetNeighbor(Cell, Dir)) == Block
				|| LevelRoomPiecesImpl::FindFaceDoor(Layout, Cell, Dir) != INDEX_NONE;
			Mask |= bOpen ? 1 << Index : 0;
		}
		return Mask;
	}

	TArray<FLevelRoomPiece> Collect(const FLevelRoomLayout& Layout)
	{
		TArray<FLevelRoomPiece> Pieces;
		for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
		{
			for (const FLevelCell& Cell : Layout.Blocks[Block].Cells)
			{
				LevelRoomPiecesImpl::AddCellPieces(Layout, Block, Cell, Pieces);
				LevelRoomPiecesImpl::AddStripes(Layout, Block, Cell, Pieces);
			}
			for (const FLevelCell& Air : Layout.Blocks[Block].Air)
			{
				LevelRoomPiecesImpl::AddAirPieces(Layout, Block, Air, Pieces);
			}
		}
		return Pieces;
	}
}
