// Checks of level tiles (LevelTiles R6).

#include "LevelGen/Tiles/LevelTileValidation.h"

#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileEnvelope.h"
#include "LevelGen/Tiles/LevelTileMeasure.h"

namespace LevelTileValidationPrivate
{
	/** How far a floor's top may be off the origin, cm. */
	constexpr double FloorTopTolerance = 5.0;

	void Add(TArray<FLevelTileIssue>& Issues, const ELevelTileIssueSeverity Severity, FString Message)
	{
		Issues.Add({Severity, MoveTemp(Message)});
	}

	bool IsCorridorRole(const ELevelTileRole Role)
	{
		return Role == ELevelTileRole::Stripe || Role == ELevelTileRole::DoorStripe || Role == ELevelTileRole::Chamfer
			|| Role == ELevelTileRole::Niche;
	}

	bool IsWalkableRole(const ELevelTileRole Role)
	{
		return Role == ELevelTileRole::Floor || Role == ELevelTileRole::Ramp || Role == ELevelTileRole::Grate;
	}

	void CheckFilters(const ULevelTile& Tile, TArray<FLevelTileIssue>& Issues)
	{
		if (Tile.Weight <= 0.f)
		{
			Add(Issues, ELevelTileIssueSeverity::Warning, TEXT("Weight is 0: the tile is never picked."));
		}
		if (Tile.Layers != 0 && Tile.Role != ELevelTileRole::Chamfer)
		{
			Add(Issues, ELevelTileIssueSeverity::Warning, TEXT("Layers only filters chamfers; other pieces are one layer high."));
		}
		if (IsCorridorRole(Tile.Role) && !Tile.RoomKinds.IsEmpty() && !Tile.RoomKinds.Contains(ELevelRoomKind::Corridor))
		{
			Add(Issues, ELevelTileIssueSeverity::Warning, TEXT("This role exists only in corridors, but Room Kinds leaves Corridor out."));
		}
	}

	void CheckGeometry(const ULevelTile& Tile, const FLevelTileMeasure& Measure, const FLevelRoomGeometry& Geometry, TArray<FLevelTileIssue>& Issues)
	{
		if (!Measure.Bounds.IsValid)
		{
			Add(Issues, ELevelTileIssueSeverity::Error, TEXT("The prefab has no visible geometry."));
			return;
		}
		const FBox Envelope = LevelTileEnvelope::Get(Tile.Role, Geometry);
		if (!Envelope.IsInside(Measure.Bounds))
		{
			Add(Issues, ELevelTileIssueSeverity::Error, FString::Printf(TEXT("Geometry %s - %s is out of the role's space %s - %s: check the pivot and the scale."),
				*Measure.Bounds.Min.ToCompactString(), *Measure.Bounds.Max.ToCompactString(), *Envelope.Min.ToCompactString(), *Envelope.Max.ToCompactString()));
		}
		const bool bFloor = Tile.Role == ELevelTileRole::Floor || Tile.Role == ELevelTileRole::Grate;
		if (bFloor && FMath::Abs(Measure.Bounds.Max.Z) > FloorTopTolerance)
		{
			Add(Issues, ELevelTileIssueSeverity::Error, FString::Printf(TEXT("The floor's top is at Z = %.0f; it must be at the origin (Z = 0)."), Measure.Bounds.Max.Z));
		}
		if (IsWalkableRole(Tile.Role) && !Measure.bBlocksPawn)
		{
			Add(Issues, ELevelTileIssueSeverity::Error, TEXT("Nothing in the prefab blocks pawns: players fall through."));
		}
	}
}

TArray<FLevelTileIssue> LevelTileValidation::Check(const ULevelTile& Tile, const FLevelTileMeasure* Measure, const FLevelRoomGeometry& Geometry)
{
	using namespace LevelTileValidationPrivate;
	TArray<FLevelTileIssue> Issues;
	if (Tile.Prefab.IsNull())
	{
		Add(Issues, ELevelTileIssueSeverity::Error, TEXT("No prefab."));
	}
	CheckFilters(Tile, Issues);
	if (Measure)
	{
		CheckGeometry(Tile, *Measure, Geometry, Issues);
	}
	return Issues;
}

TArray<FLevelTileIssue> LevelTileValidation::CheckInWorld(UWorld& World, const ULevelTile& Tile, const FLevelRoomGeometry& Geometry)
{
	UClass* Prefab = Tile.Prefab.LoadSynchronous();
	if (!Prefab)
	{
		TArray<FLevelTileIssue> Issues = Check(Tile, nullptr, Geometry);
		if (!Tile.Prefab.IsNull())
		{
			LevelTileValidationPrivate::Add(Issues, ELevelTileIssueSeverity::Error, FString::Printf(TEXT("Prefab %s does not load."), *Tile.Prefab.ToString()));
		}
		return Issues;
	}
	const FLevelTileMeasure Measure = LevelTileMeasure::Measure(World, *Prefab);
	return Check(Tile, &Measure, Geometry);
}
