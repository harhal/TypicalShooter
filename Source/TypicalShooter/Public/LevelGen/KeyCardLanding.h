// Where a key card that comes off its boss lies down (BossArena R7d, R7e): on the arena's floor beside him, where a player can walk
// to, clear of walls, cover, edges and his remains. There is always such a place: failing all else an enemy's spawn point of the arena.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelCell.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "KeyCardLanding.generated.h"

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FKeyCardLandingSettings
{
	GENERATED_BODY()

	/** This far around the card there is floor and no wall. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Landing", meta = (ClampMin = 0, Units = "cm"))
	float Room = 0.f;

	/** The card lies no higher or lower than this from the floor of its cell: not on a cover, not in a pit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Landing", meta = (ClampMin = 0, Units = "cm"))
	float StepHeight = 0.f;

	/** How deep the floor is looked for. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Landing", meta = (ClampMin = 0, Units = "cm"))
	float FloorReach = 0.f;

	/** From the middle of a heap of scrap, or of anything else left of the boss, to the card. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Landing", meta = (ClampMin = 0, Units = "cm"))
	float ClearOfRemains = 0.f;

	/** If its place is taken, it goes around the boss in circles this far apart... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Landing", meta = (ClampMin = 0, Units = "cm"))
	float CircleStep = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Landing", meta = (ClampMin = 1))
	int32 Circles = 1;

	/** ... trying this many places of each. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Landing", meta = (ClampMin = 1))
	int32 PlacesPerCircle = 1;
};

/** The floor a card may lie on. */
struct TYPICALSHOOTER_API FKeyCardArena
{
	TSet<FLevelCell> Cells;
	FLevelRoomGeometry Geometry;
	/** Enemies come there, so there is floor and a way to it. */
	TArray<FVector> SpawnPoints;

	/** The middle of the floor of the cell Place is in; not set outside the arena. */
	TOptional<FVector> FindCellFloor(const FVector& Place) const;
};

namespace KeyCardLanding
{
	/** A place on the floor for the card of a boss at Body, the nearest to Wanted that will do. KeepClear: what is left of him and other heaps. */
	TYPICALSHOOTER_API FVector Find(const UWorld& World, const FKeyCardArena& Arena, const FKeyCardLandingSettings& Settings, const FVector& Body,
		const FVector& Wanted, TConstArrayView<FVector> KeepClear);

	/** Nothing of KeepClear lies over Place. */
	TYPICALSHOOTER_API bool IsClear(const FKeyCardLandingSettings& Settings, const FVector& Place, TConstArrayView<FVector> KeepClear);
}
