#include "LevelGen/Rooms/LevelRoomCorridorPath.h"

#include "Algo/Reverse.h"

namespace LevelRoomCorridorPathImpl
{
	/** A step of the way: a cell and how one came into it. */
	struct FStep
	{
		FLevelCell Cell;
		/** The face one walked through last; stairs keep it. */
		int32 Face = 0;
		/** By stairs. */
		bool bByStairs = false;
		/** The step before; INDEX_NONE: through the door of a From corridor, in cell DoorCell. */
		int32 Before = INDEX_NONE;
		FLevelCell DoorCell;
		/** Cells since the way's start or its last stairs, counted up to the shortest corridor. */
		int32 Run = 1;

		/** Steps that can go on the same way. */
		FIntVector GetKind() const { return FIntVector(Face, bByStairs ? 1 : 0, Run); }
	};

	TArray<int32> MakeShuffledFaces(FRandomStream& Random)
	{
		TArray<int32> Faces;
		for (int32 Face = 0; Face < HexFaces::Num; ++Face)
		{
			Faces.Insert(Face, Random.RandRange(0, Face));
		}
		return Faces;
	}

	/** Breadth first over the free cells; ends at a cell with a face to a passable cell of the target. */
	class FSearch
	{
	public:
		FSearch(const FLevelRoomLayout& InLayout, const LevelRooms::FLevelCorridorPathRequest& InRequest, FRandomStream& InRandom)
			: Layout(InLayout), Request(InRequest), Random(InRandom)
		{
		}

		/** The steps from the first cell to the last; empty if there is no way. */
		TArray<FStep> Find()
		{
			AddStarts();
			for (int32 Index = 0; Index < Steps.Num(); ++Index)
			{
				if (CanEndRun(Steps[Index]) && FindDoorFace(Steps[Index].Cell) != INDEX_NONE)
				{
					return Collect(Index);
				}
				AddNext(Index);
			}
			return {};
		}

		/** The face of Cell towards a passable cell of the target; INDEX_NONE if it does not touch one. */
		int32 FindDoorFace(const FLevelCell& Cell) const
		{
			for (int32 Face = 0; Face < HexFaces::Num; ++Face)
			{
				const FLevelCell Beside = LevelCells::GetNeighbor(Cell, LevelCells::FromIndex(Face));
				if (Layout.GetBlockAt(Beside) == Request.Target && !Layout.IsBlockingCell(Beside) && !Layout.IsRampCell(Beside))
				{
					return Face;
				}
			}
			return INDEX_NONE;
		}

	private:
		/** A corridor may end here: it is long enough, and a cell with stairs has nothing else. */
		bool CanEndRun(const FStep& Step) const
		{
			return !Step.bByStairs && Step.Run >= Request.Length.Min;
		}

		void AddStarts()
		{
			TArray<FLevelCell> Cells;
			for (const int32 Block : Request.From)
			{
				for (const FLevelCell& Cell : Layout.Blocks[Block].Cells)
				{
					if (!Layout.IsStairCell(Cell))
					{
						Cells.Insert(Cell, Random.RandRange(0, Cells.Num()));
					}
				}
			}
			for (const FLevelCell& Cell : Cells)
			{
				for (const int32 Face : MakeShuffledFaces(Random))
				{
					Add({LevelCells::GetNeighbor(Cell, LevelCells::FromIndex(Face)), Face, false, INDEX_NONE, Cell});
				}
			}
		}

		void AddNext(const int32 Index)
		{
			const FStep Step = Steps[Index];
			for (const int32 Face : MakeShuffledFaces(Random))
			{
				// Off the stairs only straight on.
				if (!Step.bByStairs || Face == Step.Face)
				{
					Add({LevelCells::GetNeighbor(Step.Cell, LevelCells::FromIndex(Face)), Face, false, Index, {}, FMath::Min(Step.Run + 1, Request.Length.Min + 1)});
				}
			}
			// Stairs take a cell of the same corridor before them, and no stairs right before them.
			if (Step.Run > 1 && CanEndRun(Step))
			{
				Add({LevelCells::GetNeighbor(Step.Cell, ELevelCellDir::Up), Step.Face, true, Index});
				Add({LevelCells::GetNeighbor(Step.Cell, ELevelCellDir::Down), Step.Face, true, Index});
			}
		}

		void Add(const FStep& Step)
		{
			const TPair<FLevelCell, FIntVector> Key(Step.Cell, Step.GetKind());
			if (Layout.IsFree(Step.Cell) && !Seen.Contains(Key) && !TouchesItself(Step))
			{
				Seen.Add(Key);
				Steps.Add(Step);
			}
		}

		/** The way never comes beside itself: cells of one corridor have no wall between them. */
		bool TouchesItself(const FStep& Step) const
		{
			for (int32 Index = Step.Before; Index != INDEX_NONE; Index = Steps[Index].Before)
			{
				ELevelCellDir Dir;
				const FLevelCell& Other = Steps[Index].Cell;
				if (Other == Step.Cell || (Index != Step.Before && LevelCells::DirTowards(Other, Step.Cell, Dir) && !LevelCells::IsVertical(Dir)))
				{
					return true;
				}
			}
			return false;
		}

		TArray<FStep> Collect(int32 Index) const
		{
			TArray<FStep> Way;
			for (; Index != INDEX_NONE; Index = Steps[Index].Before)
			{
				Way.Add(Steps[Index]);
			}
			Algo::Reverse(Way);
			return Way;
		}

		const FLevelRoomLayout& Layout;
		const LevelRooms::FLevelCorridorPathRequest& Request;
		FRandomStream& Random;
		TArray<FStep> Steps;
		TSet<TPair<FLevelCell, FIntVector>> Seen;
	};

	/** The steps new corridors start at: stairs part them, and a run longer than a corridor is cut into even ones. */
	TArray<int32> FindStarts(const TArray<FStep>& Way, const int32 MaxLength)
	{
		TArray<int32> Starts;
		for (int32 Begin = 0; Begin < Way.Num();)
		{
			int32 End = Begin + 1;
			while (End < Way.Num() && !Way[End].bByStairs)
			{
				++End;
			}
			const int32 Count = FMath::DivideAndRoundUp(End - Begin, FMath::Max(1, MaxLength));
			for (int32 Piece = 0; Piece < Count; ++Piece)
			{
				Starts.Add(Begin + (End - Begin) * Piece / Count);
			}
			Begin = End;
		}
		return Starts;
	}

	/** Builds the corridors of Way and the doors between them; false if a door is not allowed. */
	bool Build(FLevelRoomLayout& Layout, const TArray<FStep>& Way, const LevelRooms::FLevelCorridorPathRequest& Request)
	{
		const TArray<int32> Starts = FindStarts(Way, Request.Length.Max);
		for (int32 Piece = 0; Piece < Starts.Num(); ++Piece)
		{
			TArray<FLevelCell> Cells;
			for (int32 Index = Starts[Piece]; Index < (Starts.IsValidIndex(Piece + 1) ? Starts[Piece + 1] : Way.Num()); ++Index)
			{
				Cells.Add(Way[Index].Cell);
			}
			Layout.AddBlock(ELevelRoomKind::Corridor, Cells, Request.Zone);
		}
		for (const int32 Index : Starts)
		{
			const FLevelCell From = Index == 0 ? Way[0].DoorCell : Way[Index - 1].Cell;
			ELevelCellDir Dir;
			if (!LevelCells::DirTowards(From, Way[Index].Cell, Dir) || LevelRooms::AddDoor(Layout, From, Dir, ELevelDoorState::Open) == INDEX_NONE)
			{
				return false;
			}
		}
		return true;
	}

	/** A door from a From corridor that touches the target already. */
	bool JoinTouching(FLevelRoomLayout& Layout, const LevelRooms::FLevelCorridorPathRequest& Request, const FSearch& Search)
	{
		for (const int32 Block : Request.From)
		{
			const TArray<FLevelCell> Cells = Layout.Blocks[Block].Cells;
			for (const FLevelCell& Cell : Cells)
			{
				const int32 Face = Search.FindDoorFace(Cell);
				if (Face != INDEX_NONE && LevelRooms::AddDoor(Layout, Cell, LevelCells::FromIndex(Face), Request.Door) != INDEX_NONE)
				{
					return true;
				}
			}
		}
		return false;
	}
}

bool LevelRooms::LayCorridorTo(FLevelRoomLayout& Layout, const FLevelCorridorPathRequest& Request, FRandomStream& Random)
{
	using namespace LevelRoomCorridorPathImpl;
	FSearch Search(Layout, Request, Random);
	if (JoinTouching(Layout, Request, Search))
	{
		return true;
	}
	const TArray<FStep> Way = Search.Find();
	if (Way.IsEmpty())
	{
		return false;
	}
	FLevelRoomLayout Laid = Layout;
	const int32 Face = Search.FindDoorFace(Way.Last().Cell);
	if (!Build(Laid, Way, Request) || AddDoor(Laid, Way.Last().Cell, LevelCells::FromIndex(Face), Request.Door) == INDEX_NONE)
	{
		return false;
	}
	Layout = MoveTemp(Laid);
	return true;
}
