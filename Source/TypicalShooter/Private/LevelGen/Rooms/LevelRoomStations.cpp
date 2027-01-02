#include "LevelGen/Rooms/LevelRoomStations.h"

#include "Engine/World.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/LevelSeeds.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelCellOccupancy.h"
#include "LevelGen/Rooms/LevelEncounter.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Rooms/LevelRoomPointTiles.h"
#include "TypicalShooter.h"

namespace LevelRoomStationsImpl
{
	/** Degrees from one face to the next. */
	double GetFaceStep()
	{
		return FMath::RadiansToDegrees(UE_DOUBLE_TWO_PI) / HexFaces::Num;
	}

	/** The faces that look along Yaw: one, or the two beside a corner. */
	int32 GetFacesAlong(const double Yaw)
	{
		int32 Mask = 0;
		for (int32 Face = 0; Face < HexFaces::Num; ++Face)
		{
			const bool bAlong = FMath::Abs(FMath::FindDeltaAngleDegrees(Yaw, Face * GetFaceStep())) < GetFaceStep() * 0.5 + UE_KINDA_SMALL_NUMBER;
			Mask |= bAlong ? 1 << Face : 0;
		}
		return Mask;
	}

	/** The faces of Cell to other cells of its block: doors lead out of it. */
	int32 GetFacesInside(const FLevelRoomLayout& Layout, const FLevelCell& Cell)
	{
		int32 Mask = 0;
		for (int32 Face = 0; Face < HexFaces::Num; ++Face)
		{
			const FLevelCell Next = LevelCells::GetNeighbor(Cell, LevelCells::FromIndex(Face));
			Mask |= Layout.GetBlockAt(Next) == Layout.GetBlockAt(Cell) ? 1 << Face : 0;
		}
		return Mask;
	}

	/** With a wall behind and the arena ahead, as squarely away from the walls of Cell as there is; unset without one. */
	TOptional<double> GetYawFromWalls(const FLevelRoomLayout& Layout, const FLevelCell& Cell)
	{
		const int32 Open = LevelRoomPieces::GetOpenFaces(Layout, Cell);
		const int32 Inside = GetFacesInside(Layout, Cell);
		FVector Away = FVector::ZeroVector;
		for (int32 Face = 0; Face < HexFaces::Num; ++Face)
		{
			Away -= Open & 1 << Face ? FVector::ZeroVector : FRotator(0.0, Face * GetFaceStep(), 0.0).Vector();
		}
		TOptional<double> Best;
		double BestShare = 0.0;
		// Towards every face and every corner.
		for (int32 Turn = 0; Turn < HexFaces::Num * 2; ++Turn)
		{
			const double Yaw = Turn * GetFaceStep() * 0.5;
			const double Share = FRotator(0.0, Yaw, 0.0).Vector() | Away;
			const int32 Ahead = GetFacesAlong(Yaw);
			const bool bFits = (Inside & Ahead) == Ahead && !(Open & GetFacesAlong(Yaw + HexFaces::Half * GetFaceStep()));
			if (bFits && (!Best || Share > BestShare))
			{
				Best = Yaw;
				BestShare = Share;
			}
		}
		return Best;
	}

	/** The arena has a cell for an enemy to appear on besides Cell. */
	bool LeavesSpawnCell(const FLevelRoomLayout& Layout, const int32 Block, const FLevelCell& Cell, const FLevelCellOccupancy& Occupancy)
	{
		TSet<FLevelCell> Taken = Occupancy.GetCells();
		Taken.Add(Cell);
		return Layout.Blocks[Block].Cells.ContainsByPredicate([&](const FLevelCell& Other) { return LevelRoomPointTiles::IsSpawnCell(Layout, Other, Taken); });
	}

	int32 GetLowestLayer(const FLevelBlock& Block)
	{
		int32 Lowest = MAX_int32;
		for (const FLevelCell& Cell : Block.Cells)
		{
			Lowest = FMath::Min(Lowest, Cell.Layer);
		}
		return Lowest;
	}

	TArray<FLevelStationSpot> FindSpots(const FLevelRoomLayout& Layout, const int32 Block, const TSet<FLevelCell>& KeptClear, const FLevelCellOccupancy& Occupancy)
	{
		const int32 Floor = GetLowestLayer(Layout.Blocks[Block]);
		TArray<FLevelStationSpot> Spots;
		for (const FLevelCell& Cell : Layout.Blocks[Block].Cells)
		{
			const TOptional<double> Yaw = Cell.Layer == Floor && Occupancy.IsFree(Cell) && !KeptClear.Contains(Cell)
				&& LeavesSpawnCell(Layout, Block, Cell, Occupancy) ? GetYawFromWalls(Layout, Cell) : TOptional<double>();
			if (Yaw)
			{
				Spots.Add({nullptr, Cell, *Yaw});
			}
		}
		return Spots;
	}

	/** Away from the doors if there is such a place; a tiny arena has doors in all its cells: then by a wall beside one, the way past it stays free. */
	TOptional<FLevelStationSpot> Pick(const FLevelRoomLayout& Layout, const int32 Block, const FLevelCellOccupancy& Occupancy, FRandomStream& Random)
	{
		for (const bool bAwayFromDoors : {true, false})
		{
			const TArray<FLevelStationSpot> Spots = FindSpots(Layout, Block, LevelRooms::GetCellsKeptClear(Layout, bAwayFromDoors), Occupancy);
			if (!Spots.IsEmpty())
			{
				return Spots[Random.RandRange(0, Spots.Num() - 1)];
			}
		}
		return {};
	}
}

TArray<TArray<TSubclassOf<AActor>>> LevelRoomStations::GetWanted(const TArray<const ULevelRoomStyle*>& BlockStyles)
{
	TArray<TArray<TSubclassOf<AActor>>> Wanted;
	for (const ULevelRoomStyle* Style : BlockStyles)
	{
		const ULevelArenaStyle* Arena = Cast<ULevelArenaStyle>(Style);
		Wanted.Add(Arena && Arena->Encounter ? Arena->Encounter->Stations : TArray<TSubclassOf<AActor>>());
	}
	return Wanted;
}

TArray<FLevelStationSpot> LevelRoomStations::Place(const FLevelRoomLayout& Layout, const TArray<TArray<TSubclassOf<AActor>>>& Wanted, FLevelCellOccupancy& Occupancy)
{
	using namespace LevelRoomStationsImpl;
	FRandomStream Random = LevelSeeds::MakeStream(Layout.Seed, ELevelSeedStream::LevelRoomStations);
	TArray<FLevelStationSpot> Placed;
	for (int32 Block = 0; Block < Layout.Blocks.Num() && Block < Wanted.Num(); ++Block)
	{
		for (const TSubclassOf<AActor>& Station : Wanted[Block])
		{
			TOptional<FLevelStationSpot> Spot = Layout.Blocks[Block].IsArena() ? Pick(Layout, Block, Occupancy, Random) : TOptional<FLevelStationSpot>();
			if (Spot)
			{
				Spot->Station = Station;
				Occupancy.Claim({Spot->Cell}, ELevelTileRole::Structure);
				Placed.Add(*Spot);
			}
			else
			{
				UE_LOG(LogTypicalShooter, Log, TEXT("Block %d has no place for the station %s"), Block, *GetNameSafe(Station));
			}
		}
	}
	return Placed;
}

TArray<AActor*> LevelRoomStations::Spawn(AActor& Owner, const TArray<FLevelStationSpot>& Spots, const FLevelRoomGeometry& Geometry)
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
		const FRotator Rotation(0.0, Spot.Yaw, 0.0);
		const FVector Location = Geometry.GetCellLocation(Spot.Cell) - ULevelGenSettings::Get().StationShiftToWall * Rotation.Vector();
		if (AActor* Station = Spot.Station ? Owner.GetWorld()->SpawnActor<AActor>(Spot.Station, Location, Rotation, Params) : nullptr)
		{
			Stations.Add(Station);
		}
	}
	return Stations;
}
