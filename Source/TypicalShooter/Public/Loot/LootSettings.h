// Project-wide loot generation settings (Project Settings -> Game -> Loot).

#pragma once

#include "CoreMinimal.h"
#include "Curves/CurveFloat.h"
#include "Engine/DeveloperSettings.h"
#include "LootSettings.generated.h"

class ULootTable;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Loot"))
class TYPICALSHOOTER_API ULootSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	/** Multiplier for ranges that scale with level; the level is clamped to the scale (DifficultyLevel::Clamp). */
	float GetLevelMultiplier(int32 Level) const;

	/** X = loot level, Y = multiplier. Empty curve = 1. */
	UPROPERTY(Config, EditAnywhere, Category = "Level")
	FRuntimeFloatCurve LevelMultiplier;

	/** Rolled instead of a table all of whose items are for closed slots: something every player can use (LootGeneration R15). */
	UPROPERTY(Config, EditAnywhere, Category = "Areas")
	TSoftObjectPtr<ULootTable> FallbackTable;

	/** Between the lines of a description. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText LineSeparator;
};
