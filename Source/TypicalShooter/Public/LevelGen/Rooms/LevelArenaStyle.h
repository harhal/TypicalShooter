// Arena style (Run R12-R14, BiomeSettings R6): a room style with the arena's enemies and the looks of its
// destructible puzzle triggers. Big / small arenas pick theirs from the biome's weighted lists.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Rooms/LevelRoomStyle.h"
#include "LevelGen/Rooms/Puzzles/ArenaDestructibleVariant.h"
#include "LevelArenaStyle.generated.h"

class ULevelEncounter;

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelArenaStyle : public ULevelRoomStyle
{
	GENERATED_BODY()

public:
	/** The enemies of the arena's fight, required: only arenas fight (BiomeSettings R6a, R6b). The boss is not here: it comes
	 *  from the biome's tier, so a boss arena style needs no encounter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemies")
	TObjectPtr<const ULevelEncounter> Encounter;

	/** Spawn point tiles of a small arena of this style, as far as it has free cells (TileOccupancy R4a). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemies", meta = (ClampMin = 1))
	int32 SmallArenaSpawnTiles = 1;

	/** Spawn point tiles of a big arena of this style, as far as it has free cells (TileOccupancy R4a). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemies", meta = (ClampMin = 1))
	int32 BigArenaSpawnTiles = 1;

	/** The spawn point tiles an arena of Kind wants (a style serves big and small arenas). */
	int32 GetSpawnTileCount(const ELevelRoomKind Kind) const
	{
		return Kind == ELevelRoomKind::SmallArena ? SmallArenaSpawnTiles : BigArenaSpawnTiles;
	}

	/** Looks of the destructible trigger by weight (PuzzleSlots R11); none = the PuzzleDestructible tile's own look. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzles")
	TArray<FArenaDestructibleVariant> DestructibleVariants;
};
