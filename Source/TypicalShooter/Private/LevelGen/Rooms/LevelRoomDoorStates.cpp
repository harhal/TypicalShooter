#include "LevelGen/Rooms/LevelRoomDoorStates.h"

#include "LevelGen/Rooms/LevelRoomsParams.h"

namespace LevelRoomDoorStatesImpl
{
	/** A face where two blocks touch on one layer; A < B. */
	struct FTouch
	{
		FLevelCell Cell;
		ELevelCellDir Dir = ELevelCellDir::Right;
		int32 A = INDEX_NONE;
		int32 B = INDEX_NONE;
	};

	template <typename T>
	void Shuffle(TArray<T>& Items, FRandomStream& Random)
	{
		for (int32 Index = Items.Num() - 1; Index > 0; --Index)
		{
			Items.Swap(Index, Random.RandRange(0, Index));
		}
	}

	/** One random touching face for every pair of touching blocks, in block order. */
	TArray<FTouch> FindTouchingPairs(const FLevelRoomLayout& Layout, FRandomStream& Random)
	{
		TArray<TArray<FTouch>> Faces;
		TMap<TPair<int32, int32>, int32> PairIndex;
		for (int32 A = 0; A < Layout.Blocks.Num(); ++A)
		{
			for (const FLevelCell& Cell : Layout.Blocks[A].Cells)
			{
				for (int32 Dir = 0; Dir < HexFaces::Num; ++Dir)
				{
					const int32 B = Layout.GetBlockAt(LevelCells::GetNeighbor(Cell, LevelCells::FromIndex(Dir)));
					if (B > A)
					{
						const int32* Found = PairIndex.Find({A, B});
						const int32 Index = Found ? *Found : PairIndex.Add({A, B}, Faces.AddDefaulted());
						Faces[Index].Add({Cell, LevelCells::FromIndex(Dir), A, B});
					}
				}
			}
		}
		TArray<FTouch> Pairs;
		for (const TArray<FTouch>& PairFaces : Faces)
		{
			Pairs.Add(PairFaces[Random.RandRange(0, PairFaces.Num() - 1)]);
		}
		return Pairs;
	}

	bool IsPlain(const FLevelBlock& Block)
	{
		return Block.IsCorridor() || Block.Kind == ELevelRoomKind::Normal;
	}

	bool HasDoor(const FLevelRoomLayout& Layout, const FTouch& Touch)
	{
		return Layout.FindDoor(Touch.A, Touch.B) != INDEX_NONE;
	}

	void AddLoops(FLevelRoomLayout& Layout, const TArray<FTouch>& Pairs, const float Chance, FRandomStream& Random)
	{
		for (const FTouch& Touch : Pairs)
		{
			const FLevelBlock& A = Layout.Blocks[Touch.A];
			const FLevelBlock& B = Layout.Blocks[Touch.B];
			if (IsPlain(A) && IsPlain(B) && A.Zone == B.Zone && !HasDoor(Layout, Touch) && Random.FRand() < Chance)
			{
				LevelRooms::AddDoor(Layout, Touch.Cell, Touch.Dir, ELevelDoorState::Open);
			}
		}
	}

	void MakeUnlocked(FLevelRoomLayout& Layout, const float Share, FRandomStream& Random)
	{
		for (FLevelDoor& Door : Layout.Doors)
		{
			if (Door.State == ELevelDoorState::Open && !Door.Joins(Layout.Entrance) && Random.FRand() < Share)
			{
				Door.State = ELevelDoorState::Unlocked;
			}
		}
	}

	void AddBypasses(FLevelRoomLayout& Layout, TArray<FTouch> Pairs, const int32 Count, FRandomStream& Random)
	{
		Shuffle(Pairs, Random);
		int32 Added = 0;
		for (const FTouch& Touch : Pairs)
		{
			const FLevelBlock& A = Layout.Blocks[Touch.A];
			const FLevelBlock& B = Layout.Blocks[Touch.B];
			if (Added >= Count || !IsPlain(A) || !IsPlain(B) || A.Zone == B.Zone || HasDoor(Layout, Touch))
			{
				continue;
			}
			// The mechanism stands on the side the player comes from: the lower zone.
			const bool bFromA = A.Zone < B.Zone;
			const FLevelCell Cell = bFromA ? Touch.Cell : LevelCells::GetNeighbor(Touch.Cell, Touch.Dir);
			const int32 Door = LevelRooms::AddDoor(Layout, Cell, bFromA ? Touch.Dir : LevelCells::Opposite(Touch.Dir), ELevelDoorState::Mechanism);
			if (Door != INDEX_NONE)
			{
				FLevelMechanismSpot& Mechanism = Layout.Mechanisms.AddDefaulted_GetRef();
				Mechanism.Cell = Cell;
				Mechanism.Door = Door;
				Mechanism.KeyBlock = LevelRooms::PickKeyBlock(Layout, FMath::Min(A.Zone, B.Zone), Random);
				++Added;
			}
		}
	}

	bool CanHaveBrokenDoor(const FLevelBlock& Block)
	{
		return Block.Kind != ELevelRoomKind::Entrance && Block.Kind != ELevelRoomKind::MainExit && !Block.IsArenaDeadEnd();
	}

	void AddBrokenDoors(FLevelRoomLayout& Layout, const TArray<FTouch>& Pairs, const float Share, FRandomStream& Random)
	{
		TArray<FTouch> WithArena;
		TArray<FTouch> Others;
		for (const FTouch& Touch : Pairs)
		{
			const FLevelBlock& A = Layout.Blocks[Touch.A];
			const FLevelBlock& B = Layout.Blocks[Touch.B];
			if (CanHaveBrokenDoor(A) && CanHaveBrokenDoor(B) && !HasDoor(Layout, Touch))
			{
				(A.IsArena() || B.IsArena() ? WithArena : Others).Add(Touch);
			}
		}
		Shuffle(WithArena, Random);
		Shuffle(Others, Random);
		WithArena.Append(Others);
		const int32 Count = FMath::RoundToInt32(Share * WithArena.Num());
		for (int32 Index = 0; Index < Count; ++Index)
		{
			LevelRooms::AddDoor(Layout, WithArena[Index].Cell, WithArena[Index].Dir, ELevelDoorState::Broken);
		}
	}
}

namespace LevelRooms
{
	void AssignDoors(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random)
	{
		using namespace LevelRoomDoorStatesImpl;
		const TArray<FTouch> Pairs = FindTouchingPairs(Layout, Random);
		AddLoops(Layout, Pairs, Params.LoopChance, Random);
		MakeUnlocked(Layout, Params.UnlockedShare, Random);
		AddBypasses(Layout, Pairs, Params.BypassCount, Random);
		AddBrokenDoors(Layout, Pairs, Params.BrokenDoorShare, Random);
	}

	int32 PickKeyBlock(const FLevelRoomLayout& Layout, const int32 Zone, FRandomStream& Random)
	{
		TArray<int32> Rooms;
		for (int32 Id = 0; Id < Layout.Blocks.Num(); ++Id)
		{
			// Keys lie in corridors: there are no normal rooms (BiomeSettings R10).
			if (Layout.Blocks[Id].IsCorridor() && !Layout.Blocks[Id].Cells.IsEmpty() && Layout.Blocks[Id].Zone <= Zone)
			{
				Rooms.Add(Id);
			}
		}
		return Rooms.IsEmpty() ? INDEX_NONE : Rooms[Random.RandRange(0, Rooms.Num() - 1)];
	}
}
