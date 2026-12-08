// How enemies grow with their level (Run R9, R10): Project Settings -> Game -> Enemy Level.

#pragma once

#include "CoreMinimal.h"
#include "Curves/CurveFloat.h"
#include "Engine/DeveloperSettings.h"
#include "EnemyLevelSettings.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Enemy Level"))
class TYPICALSHOOTER_API UEnemyLevelSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	static constexpr int32 MinLevel = 1;
	static constexpr int32 MaxLevel = 100;

	UEnemyLevelSettings();

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	static int32 ClampLevel(int32 Level);

	float GetHealthMultiplier(int32 Level) const;
	float GetDamageMultiplier(int32 Level) const;
	float GetSpreadMultiplier(int32 Level) const;
	float GetBurstIntervalMultiplier(int32 Level) const;
	float GetMoveSpeedMultiplier(int32 Level) const;

	/** X = enemy level, Y = max health multiplier. Empty curve = 1. */
	UPROPERTY(Config, EditAnywhere, Category = "Level")
	FRuntimeFloatCurve HealthMultiplier;

	/** X = enemy level, Y = multiplier of the attack's damage attributes. Empty curve = 1. */
	UPROPERTY(Config, EditAnywhere, Category = "Level")
	FRuntimeFloatCurve DamageMultiplier;

	/** X = enemy level, Y = multiplier of the attack's spread (SpreadPerShot, SpreadMax): below 1 = more accurate. */
	UPROPERTY(Config, EditAnywhere, Category = "Level")
	FRuntimeFloatCurve SpreadMultiplier;

	/** X = enemy level, Y = multiplier of the pause between bursts: below 1 = fires more often. */
	UPROPERTY(Config, EditAnywhere, Category = "Level")
	FRuntimeFloatCurve BurstIntervalMultiplier;

	/** X = enemy level, Y = multiplier of the walk speed. */
	UPROPERTY(Config, EditAnywhere, Category = "Level")
	FRuntimeFloatCurve MoveSpeedMultiplier;
};
