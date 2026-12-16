// Arena style (Run R12-R14, BiomeSettings R6): a room style with the arena's enemies and own actors — cover, the puzzle
// triggers and the looks of the destructible one. Big / small arenas pick theirs from the biome's weighted lists.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomStyle.h"
#include "LevelGen/Rooms/Puzzles/ArenaDestructibleVariant.h"
#include "LevelArenaStyle.generated.h"

class AArenaPuzzleTrigger;
class ALevelCover;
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

	/** Arena cover (LevelStructures R3); None = ALevelCover. A pillar tile of the set that is a cover wins for pillars. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena")
	TSoftClassPtr<ALevelCover> CoverClass;

	/** Puzzle triggers by kind (ArenaPuzzles R2); None = AArenaTargetTrigger / AArenaDestructibleTrigger / AArenaButtonTrigger. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzles")
	TSoftClassPtr<AArenaPuzzleTrigger> TargetTrigger;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzles")
	TSoftClassPtr<AArenaPuzzleTrigger> DestructibleTrigger;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzles")
	TSoftClassPtr<AArenaPuzzleTrigger> ButtonTrigger;

	/** Looks of the destructible trigger by weight (PuzzleSlots R11); none = the trigger class's own look. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzles")
	TArray<FArenaDestructibleVariant> DestructibleVariants;
};
