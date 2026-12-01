// Item effects switched on by the power fed to the item (power grid R13; receiver abilities R8).

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "ItemFragment.h"
#include "Stats/CharacterStatBonus.h"
#include "PowerEffectsFragment.generated.h"

/** One step: active while the item gets at least Threshold power (0 = always, even unconnected). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FPowerThresholdEffect
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power Grid", meta = (ClampMin = 0))
	int32 Threshold = 0;

	/** Applied to the whole character (health, movement, ...) (R14). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power Grid")
	TSubclassOf<UGameplayEffect> CharacterEffect;

	/** Level the character effect is applied with (generated loot: the item level). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power Grid", meta = (ClampMin = 1))
	float CharacterEffectLevel = 1.f;

	/** Added to the character stats while the step is reached, whatever receivers the item feeds (receiver abilities R8). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power Grid")
	TArray<FCharacterStatBonus> StatBonuses;
};

/** Threshold effects of an item; all reached steps are active at once (R13). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FPowerEffects_ItemFragment : public FItemFragment
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power Grid")
	TArray<FPowerThresholdEffect> Effects;
};
