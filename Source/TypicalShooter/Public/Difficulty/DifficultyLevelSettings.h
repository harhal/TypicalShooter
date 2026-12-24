// The scale of the difficulty level a run level gives its loot and enemies (Project Settings -> Game -> Difficulty Level).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "DifficultyLevelSettings.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Difficulty Level"))
class TYPICALSHOOTER_API UDifficultyLevelSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	/** Levels go from 1 to this. */
	UPROPERTY(Config, EditAnywhere, Category = "Level", meta = (ClampMin = 1))
	int32 MaxLevel = 0;
};

namespace DifficultyLevel
{
	TYPICALSHOOTER_API int32 GetMax();
	/** Level within the scale. */
	TYPICALSHOOTER_API int32 Clamp(int32 Level);
}
