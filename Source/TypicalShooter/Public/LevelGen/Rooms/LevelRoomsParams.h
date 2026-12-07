// Shape of a layered level of rooms, corridors and arenas (LevelRooms R1-R5, R9); grows with the generator steps.

#pragma once

#include "CoreMinimal.h"
#include "LevelRoomsParams.generated.h"

/** Inclusive integer range. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelSizeRange
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level", meta = (ClampMin = 0))
	int32 Min = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level", meta = (ClampMin = 0))
	int32 Max = 1;

	FLevelSizeRange() = default;
	FLevelSizeRange(const int32 InMin, const int32 InMax) : Min(InMin), Max(InMax) {}

	int32 Roll(FRandomStream& Random) const { return Random.RandRange(Min, FMath::Max(Min, Max)); }
	bool Contains(const int32 Value) const { return Value >= Min && Value <= FMath::Max(Min, Max); }
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelRoomsParams
{
	GENERATED_BODY()

	/** Every layer is a hex of this radius around the origin. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = 2))
	int32 Radius = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = 1, ClampMax = 3))
	int32 LayerCount = 3;

	/** Big arenas on the way to the main exit; the level is split into ArenaCount + 1 zones between them. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = 0))
	int32 ArenaCount = 2;

	/** Optional dead end arenas. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = 0))
	int32 SmallArenaCount = 2;

	/** Corridors and normal rooms grown in every zone. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape")
	FLevelSizeRange ZoneBlocks = {4, 6};

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sizes")
	FLevelSizeRange CorridorLength = {2, 6};

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sizes")
	FLevelSizeRange NormalSize = {2, 5};

	/** Always with a radius 1 hex core (7 cells). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sizes")
	FLevelSizeRange BigArenaSize = {7, 12};

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sizes")
	FLevelSizeRange SmallArenaSize = {3, 6};

	/** Chance that a block grown from a corridor is a corridor too (otherwise a normal room). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = 0, ClampMax = 1))
	float CorridorChance = 0.5f;

	/** Chance that a corridor grown from a corridor goes to another layer (stairs). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shape", meta = (ClampMin = 0, ClampMax = 1))
	float StairsChance = 0.3f;

	/** Chance that two touching blocks of one zone (corridor / normal room) get one more door: loops inside a zone. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Doors", meta = (ClampMin = 0, ClampMax = 1))
	float LoopChance = 0.3f;

	/** Share of the free route's plain doors that are closed and open by themselves (the rest are open doorways). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Doors", meta = (ClampMin = 0, ClampMax = 1))
	float UnlockedShare = 0.5f;

	/** Mechanism doors between touching blocks of different zones: ways around big arenas (fewer if no such blocks). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Doors", meta = (ClampMin = 0))
	int32 BypassCount = 1;

	/** Share of touching unlinked block pairs that get a broken (see-through) door, pairs with an arena first. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Doors", meta = (ClampMin = 0, ClampMax = 1))
	float BrokenDoorShare = 0.3f;
};
