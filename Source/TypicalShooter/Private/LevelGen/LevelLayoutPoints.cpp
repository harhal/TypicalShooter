#include "LevelGen/LevelLayoutPoints.h"

#include "HhGridFunctions.h"
#include "LevelGen/LevelShapeParams.h"

namespace LevelLayoutPoints
{
	/** Reshuffles tried before giving up: greedy picking may miss a valid set on one order. */
	constexpr int32 MaxShuffles = 8;

	void Shuffle(TArray<FHhAxialCoord>& Tiles, FRandomStream& Random)
	{
		for (int32 Index = Tiles.Num() - 1; Index > 0; --Index)
		{
			Tiles.Swap(Index, Random.RandRange(0, Index));
		}
	}

	bool IsFarFromAll(const FHhAxialCoord& Tile, const TArray<FHhAxialCoord>& Others, const int32 MinDistance)
	{
		for (const FHhAxialCoord& Other : Others)
		{
			if (UHhGridFunctions::GetHexDistance(Tile, Other) < MinDistance)
			{
				return false;
			}
		}
		return true;
	}

	/** A random face of a border tile that looks out of the region. */
	EHexFace PickOutwardFace(const FHhAxialCoord& Tile, const int32 Radius, FRandomStream& Random)
	{
		TArray<EHexFace> Outward;
		for (int32 Index = 0; Index < HexFaces::Num; ++Index)
		{
			const EHexFace Face = HexFaces::FromIndex(Index);
			if (UHhGridFunctions::GetHexDistance(HexFaces::GetNeighbor(Tile, Face), FHhAxialCoord(0, 0)) > Radius)
			{
				Outward.Add(Face);
			}
		}
		return Outward.IsEmpty() ? EHexFace::Right : Outward[Random.RandRange(0, Outward.Num() - 1)];
	}

	void PickGateFaces(const int32 Radius, FRandomStream& Random, FLevelPoints& OutPoints)
	{
		OutPoints.EntranceFace = PickOutwardFace(OutPoints.Entrance, Radius, Random);
		OutPoints.ExitFaces.Reset();
		for (const FHhAxialCoord& Exit : OutPoints.Exits)
		{
			OutPoints.ExitFaces.Add(PickOutwardFace(Exit, Radius, Random));
		}
	}

	/** Greedily takes tiles from Candidates (in order) that keep MinDistance to the entrance and to each other. */
	bool PickExits(const TArray<FHhAxialCoord>& Candidates, const FLevelShapeParams& Params, FLevelPoints& OutPoints)
	{
		OutPoints.Exits.Reset();
		for (const FHhAxialCoord& Tile : Candidates)
		{
			if (OutPoints.Exits.Num() == Params.ExitCount)
			{
				break;
			}
			if (IsFarFromAll(Tile, {OutPoints.Entrance}, Params.MinExitDistance) && IsFarFromAll(Tile, OutPoints.Exits, Params.MinExitDistance))
			{
				OutPoints.Exits.Add(Tile);
			}
		}
		return OutPoints.Exits.Num() == Params.ExitCount;
	}
}

namespace LevelLayout
{
	TArray<FHhAxialCoord> MakeRegion(const int32 Radius)
	{
		TArray<FHhAxialCoord> Region;
		const int32 Count = UHhGridFunctions::GetHexSpiralLength(FMath::Max(Radius, 0));
		Region.Reserve(Count);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			Region.Add(UHhGridFunctions::MakeHexAxialCoordFromSpiral(Index));
		}
		return Region;
	}

	TArray<FHhAxialCoord> MakeBorder(const int32 Radius)
	{
		const FHhAxialCoord Origin(0, 0);
		return MakeRegion(Radius).FilterByPredicate([Origin, Radius](const FHhAxialCoord& Tile)
		{
			return UHhGridFunctions::GetHexDistance(Tile, Origin) == Radius;
		});
	}

	bool PickPoints(const FLevelShapeParams& Params, FRandomStream& Random, FLevelPoints& OutPoints)
	{
		using namespace LevelLayoutPoints;
		TArray<FHhAxialCoord> Border = MakeBorder(Params.Radius);
		if (Border.IsEmpty())
		{
			return false;
		}
		for (int32 Attempt = 0; Attempt < MaxShuffles; ++Attempt)
		{
			Shuffle(Border, Random);
			OutPoints.Entrance = Border[0];
			if (PickExits(Border, Params, OutPoints))
			{
				PickGateFaces(Params.Radius, Random, OutPoints);
				return true;
			}
		}
		return false;
	}
}
