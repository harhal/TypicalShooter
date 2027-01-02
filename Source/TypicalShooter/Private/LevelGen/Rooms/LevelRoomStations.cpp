#include "LevelGen/Rooms/LevelRoomStations.h"

#include "Engine/World.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelCellOccupancy.h"
#include "LevelGen/Rooms/LevelEncounter.h"
#include "LevelGen/Rooms/LevelPieceSpawner.h"
#include "LevelGen/Rooms/LevelRoomPiecePrefabs.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Rooms/LevelRoomWalk.h"
#include "LevelGen/Tiles/LevelSlotObject.h"
#include "LevelGen/Tiles/LevelSlots.h"
#include "LevelGen/Tiles/LevelTiles.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "Recycling/RecyclingStation.h"
#include "Recycling/RecyclingStationType.h"
#include "TypicalShooter.h"

namespace LevelRoomStationsImpl
{
	struct FPlan
	{
		const FLevelRoomLayout& Layout;
		const TArray<TObjectPtr<const ULevelRoomStyle>>& Styles;
		const FLevelCellOccupancy& Occupancy;
		const FLevelRoomGeometry& Geometry;
		TArray<FLevelRoomPiece>& Pieces;

		/** Long enough, one layer high, nothing stands before it. */
		bool IsSuitable(const FLevelRoomPiece& Piece) const
		{
			return Piece.Kind == ELevelRoomPieceKind::Chamfer && Piece.Chamfer.Kind == ELevelChamferKind::Corner && Piece.Layers == 1
				&& !Piece.bStation && Occupancy.IsFree(Piece.Cell);
		}

		const ULevelTileSet* GetSet(const FLevelCell& Cell) const
		{
			const int32 Block = Layout.GetBlockAt(Cell);
			return Styles.IsValidIndex(Block) && Styles[Block] ? Styles[Block]->TileSet.Get() : nullptr;
		}

		/** The chamfer has slots a puzzle of its room may need. */
		bool IsForPuzzles(const int32 Index) const
		{
			const FLevelCell& Cell = Pieces[Index].Cell;
			const int32 Block = Layout.GetBlockAt(Cell);
			return Layout.Puzzles.ContainsByPredicate([Block](const FLevelArenaPuzzle& Puzzle) { return Puzzle.Block == Block; })
				&& !LevelSlots::Collect(LevelRoomPiecePrefabs::GetPrefab(GetSet(Cell), Pieces[Index], LevelTiles::MakePieceSeed(Layout.Seed, Index)).LoadSynchronous()).IsEmpty();
		}

		/** The station of Type in the chamfer, as its style has them; no Station: the style has no tile or no station for it. */
		FLevelStationSpot MakeSpot(const int32 Index, const URecyclingStationType& Type) const
		{
			FLevelRoomPiece Piece = Pieces[Index];
			Piece.bStation = true;
			FLevelStationSpot Spot;
			const ULevelTileSet* Set = GetSet(Piece.Cell);
			const int32 Seed = LevelTiles::MakePieceSeed(Layout.Seed, Index);
			const UClass* Tile = LevelRoomPiecePrefabs::GetPrefab(Set, Piece, Seed).LoadSynchronous();
			for (const FLevelTileSlot& Slot : LevelSlots::Collect(Tile))
			{
				if (Slot.Accepts(ELevelSlotKind::Station))
				{
					Spot.Station = LevelRoomStations::PickStation(*Set, Type, Seed);
					Spot.Place = Slot.Transform * FLevelPieceSpawner::GetPieceTransform(Geometry, Piece);
					Spot.Piece = Index;
					break;
				}
			}
			return Spot;
		}

		/** In the nearest chamfer to Arena on foot. */
		FLevelStationSpot Find(const int32 Arena, const URecyclingStationType& Type) const
		{
			const TMap<FLevelCell, int32> Steps = LevelRoomWalk::GetSteps(Layout, Layout.Blocks[Arena].Cells);
			FLevelStationSpot Best;
			TPair<bool, int32> BestOrder(true, MAX_int32);
			for (int32 Index = 0; Index < Pieces.Num(); ++Index)
			{
				const int32* Away = IsSuitable(Pieces[Index]) ? Steps.Find(Pieces[Index].Cell) : nullptr;
				const TPair<bool, int32> Order(Away && IsForPuzzles(Index), Away ? *Away : MAX_int32);
				if (!Away || !(Order < BestOrder))
				{
					continue;
				}
				const FLevelStationSpot Spot = MakeSpot(Index, Type);
				if (Spot.Station)
				{
					Best = Spot;
					Best.Arena = Arena;
					BestOrder = Order;
				}
			}
			return Best;
		}
	};
}

TArray<FLevelStationSpot> LevelRoomStations::Place(const FLevelRoomLayout& Layout, const TArray<TObjectPtr<const ULevelRoomStyle>>& Styles,
	const FLevelCellOccupancy& Occupancy, const FLevelRoomGeometry& Geometry, TArray<FLevelRoomPiece>& Pieces)
{
	const LevelRoomStationsImpl::FPlan Plan{Layout, Styles, Occupancy, Geometry, Pieces};
	TArray<FLevelStationSpot> Spots;
	for (int32 Block = 0; Block < Layout.Blocks.Num() && Block < Styles.Num(); ++Block)
	{
		const ULevelArenaStyle* Arena = Layout.Blocks[Block].IsArena() ? Cast<ULevelArenaStyle>(Styles[Block]) : nullptr;
		for (const URecyclingStationType* Type : Arena && Arena->Encounter ? ObjectPtrDecay(Arena->Encounter->Stations) : TArray<const URecyclingStationType*>())
		{
			const FLevelStationSpot Spot = Type ? Plan.Find(Block, *Type) : FLevelStationSpot();
			if (Spot.Station)
			{
				Pieces[Spot.Piece].bStation = true;
				Spots.Add(Spot);
			}
			else
			{
				UE_LOG(LogTypicalShooter, Warning, TEXT("Level stations: no chamfer for %s near the arena %d"), *GetNameSafe(Type), Block);
			}
		}
	}
	return Spots;
}

UClass* LevelRoomStations::PickStation(const ULevelTileSet& Set, const URecyclingStationType& Type, const int32 Seed)
{
	const ULevelSlotObject* Object = LevelSlotObjects::PickFitting(Set, Seed, [&Type](const ULevelSlotObject& Each)
	{
		const UClass* Prefab = Each.Kind == ELevelSlotKind::Station ? Each.Prefab.LoadSynchronous() : nullptr;
		return Prefab && Prefab->IsChildOf<ARecyclingStation>() && GetDefault<ARecyclingStation>(Prefab)->Type == &Type;
	});
	return Object ? Object->Prefab.Get() : nullptr;
}

TArray<AActor*> LevelRoomStations::Spawn(AActor& Owner, const TArray<FLevelStationSpot>& Spots)
{
	TArray<AActor*> Stations;
	if (!Owner.HasAuthority())
	{
		return Stations;
	}
	FActorSpawnParameters Params;
	Params.Owner = &Owner;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	for (const FLevelStationSpot& Spot : Spots)
	{
		if (AActor* Station = Owner.GetWorld()->SpawnActor<ARecyclingStation>(Spot.Station, Spot.Place, Params))
		{
			Stations.Add(Station);
		}
	}
	return Stations;
}
