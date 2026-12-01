// A bonus to one character stat (receiver abilities R6, R8): item threshold steps and loot modifiers are lists of these.

#pragma once

#include "CoreMinimal.h"
#include "Stats/CharacterStatsAttributeSet.h"
#include "CharacterStatBonus.generated.h"

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FCharacterStatBonus
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	ECharacterStat Stat = ECharacterStat::WeaponDamage;

	/** Percent (Armor: points) added to the stat. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float Value = 0.f;

	/** "Weapon Damage +15%" ("Armor +20" for points). */
	FText Describe() const;
};
