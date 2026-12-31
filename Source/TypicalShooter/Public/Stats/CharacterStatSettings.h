// Numbers of the crit and armor formulas: Project Settings -> Game -> Character Stats.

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

	/** Damage multiplier of a crit without Crit Damage bonuses. */
	UPROPERTY(Config, EditAnywhere, Category = "Formulas", meta = (ClampMin = "1"))
	float BaseCritMultiplier = 1.f;

	/** Armor that halves incoming damage; the reduction is Armor / (Armor + this). */
	UPROPERTY(Config, EditAnywhere, Category = "Formulas", meta = (ClampMin = "1"))
	float HalfDamageArmor = 1.f;
};
