// Arena style (Run R12-R14, BiomeSettings R6): a room style with the arena's enemies and the looks of its
// destructible puzzle triggers. Big / small arenas pick theirs from the biome's weighted lists.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomStyle.h"
#include "LevelGen/Rooms/Puzzles/ArenaDestructibleVariant.h"
#include "LevelArenaStyle.generated.h"

class ULevelEncounter;

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelArenaStyle : public ULevelRoomStyle
{
	GENERATED_BODY()

public:
	/** The enemies of the arena's fight, required: only arenas fight (BiomeSettings R6a, R6b). Bosses are not here: they come
	 *  from the biome's elevator style. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemies")
	TObjectPtr<const ULevelEncounter> Encounter;

	/** Looks of the destructible trigger by weight (PuzzleSlots R11); none = the PuzzleDestructible tile's own look. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzles")
	TArray<FArenaDestructibleVariant> DestructibleVariants;
};
