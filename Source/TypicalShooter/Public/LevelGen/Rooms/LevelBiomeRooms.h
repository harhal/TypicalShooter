// The styles a biome builds its rooms with (BiomeSettings R5): one per kind of room, weighted lists for the arenas.
// Part of ULevelBiome.

#pragma once

#include "CoreMinimal.h"
#include "LevelBiomeRooms.generated.h"

class ULevelArenaStyle;
class ULevelBossArenaStyle;
class ULevelCorridorStyle;
class ULevelElevatorStyle;
class ULevelRoomStyle;
class ULevelShopStyle;

/** An arena style a biome can give its arenas, with its weight (Run R12). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelArenaStyleEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TObjectPtr<const ULevelArenaStyle> Style;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms", meta = (ClampMin = 0))
	float Weight = 1.f;
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelBiomeRooms
{
	GENERATED_BODY()

	/** Corridors (and, for now, normal rooms). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TObjectPtr<const ULevelCorridorStyle> CorridorStyle;

	/** The entrance, the main exit and the bonus elevators. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TObjectPtr<const ULevelElevatorStyle> ElevatorStyle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TObjectPtr<const ULevelShopStyle> ShopStyle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TObjectPtr<const ULevelRoomStyle> RewardRoomStyle;

	/** Picked per arena by the level seed, by weight. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TArray<FLevelArenaStyleEntry> SmallArenaStyles;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TArray<FLevelArenaStyleEntry> BigArenaStyles;

	/** The arena of the tier's boss at the end of the main route, required (BossArena R6). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TObjectPtr<const ULevelBossArenaStyle> BossArenaStyle;
};
