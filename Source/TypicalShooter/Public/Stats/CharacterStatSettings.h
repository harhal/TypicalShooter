// Numbers of the stat formulas and how a stat bonus reads: Project Settings -> Game -> Character Stats.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "CharacterStatSettings.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Character Stats"))
class TYPICALSHOOTER_API UCharacterStatSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	/** A cooldown bonus never shortens a cooldown below this share of its base. */
	UPROPERTY(Config, EditAnywhere, Category = "Formulas", meta = (ClampMin = "0", ClampMax = "1"))
	float MinCooldownShare = 0.f;

	/** Damage multiplier of a crit without Crit Damage bonuses. */
	UPROPERTY(Config, EditAnywhere, Category = "Formulas", meta = (ClampMin = "1"))
	float BaseCritMultiplier = 1.f;

	/** Smallest divisor of the "divide" stats (fire rate, accuracy): 0.1 = a penalty slows ten times at most. */
	UPROPERTY(Config, EditAnywhere, Category = "Formulas", meta = (ClampMin = "0.01"))
	float MinDivisor = 1.f;

	/** Armor that halves incoming damage; the reduction is Armor / (Armor + this). */
	UPROPERTY(Config, EditAnywhere, Category = "Formulas", meta = (ClampMin = "1"))
	float HalfDamageArmor = 1.f;

	/** Line of a bonus in points / in percent: {0} = stat, {1} = signed value. */
	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText PointsFormat;

	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText PercentFormat;
};
