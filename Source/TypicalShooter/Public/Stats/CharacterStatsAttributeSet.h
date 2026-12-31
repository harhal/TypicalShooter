// Character stats that items change, as GAS attributes: only armor, in points; the shield item sets it. Everything else an item
// changes stays inside the build of its own slot.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "AttributeSet.h"
#include "CharacterStatsAttributeSet.generated.h"

UCLASS()
class TYPICALSHOOTER_API UCharacterStatsAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	static FGameplayAttribute GetArmorAttribute();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Points of passive damage reduction (CharacterStats::ArmorReduction). */
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "General") FGameplayAttributeData Armor;
};
