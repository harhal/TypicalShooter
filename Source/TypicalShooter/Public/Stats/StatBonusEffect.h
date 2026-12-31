// Infinite effect adding item stat bonuses to the character stats: one SetByCaller magnitude
// per stat, keyed by GetMagnitudeName.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "Stats/CharacterStatsAttributeSet.h"
#include "StatBonusEffect.generated.h"

UCLASS()
class TYPICALSHOOTER_API UStatBonusEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UStatBonusEffect();

	/** SetByCaller name of the bonus to Stat. */
	static FName GetMagnitudeName(ECharacterStat Stat);
};
