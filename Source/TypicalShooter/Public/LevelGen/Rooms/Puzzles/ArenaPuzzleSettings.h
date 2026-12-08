// Arena puzzle tuning (ArenaPuzzles R11): Project Settings -> Game -> Arena Puzzles.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleRoll.h"
#include "ArenaPuzzleSettings.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Arena Puzzles"))
class TYPICALSHOOTER_API UArenaPuzzleSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UArenaPuzzleSettings();

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Which puzzles open which rewards. */
	UPROPERTY(Config, EditAnywhere, Category = "Puzzles", meta = (ShowOnlyInnerProperties))
	FArenaPuzzleRollParams Roll;
};
