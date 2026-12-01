// Character stats ("the character sheet", receiver abilities R6): bonuses of items as GAS attributes, all zero by
// default. Weapon / grenade / shield / general stats are percents applied to a receiver's base (CharacterStats
// formulas); Armor is in points. Item effects change them with additive modifiers, so bonuses stack (R7).

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "AttributeSet.h"
#include "CharacterStatsAttributeSet.generated.h"

/** One character stat; the attribute of a stat is the property with the same name. */
UENUM(BlueprintType)
enum class ECharacterStat : uint8
{
	/** % to the damage of weapon projectiles, every type. */
	WeaponDamage UMETA(DisplayName = "Weapon Damage"),
	/** % fire rate: divides shot and burst intervals. */
	FireRate UMETA(DisplayName = "Fire Rate"),
	/** Percentage points of crit chance per projectile / grenade. */
	CritChance UMETA(DisplayName = "Crit Chance"),
	/** % accuracy: divides the aim kick and the spread growth. */
	Accuracy UMETA(DisplayName = "Accuracy"),
	/** % to the grenade explosion damage. */
	GrenadeDamage UMETA(DisplayName = "Grenade Damage"),
	/** % to the grenade explosion radius. */
	GrenadeRadius UMETA(DisplayName = "Grenade Radius"),
	/** % less grenade cooldown (never below 20 % of the base). */
	GrenadeCooldown UMETA(DisplayName = "Grenade Cooldown"),
	/** % to the shield capacity. */
	ShieldStrength UMETA(DisplayName = "Shield Strength"),
	/** % to the shield duration. */
	ShieldDuration UMETA(DisplayName = "Shield Duration"),
	/** % less shield cooldown (never below 20 % of the base). */
	ShieldCooldown UMETA(DisplayName = "Shield Cooldown"),
	/** % added to the crit multiplier (base x1.5). */
	CritDamage UMETA(DisplayName = "Crit Damage"),
	/** Points of passive damage reduction: Armor / (Armor + 100). */
	Armor UMETA(DisplayName = "Armor"),
	Count UMETA(Hidden),
};

UCLASS()
class TYPICALSHOOTER_API UCharacterStatsAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	/** Attribute of Stat (invalid for Count). */
	static FGameplayAttribute GetAttribute(ECharacterStat Stat);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Weapon") FGameplayAttributeData WeaponDamage;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Weapon") FGameplayAttributeData FireRate;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Weapon") FGameplayAttributeData CritChance;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Weapon") FGameplayAttributeData Accuracy;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Grenade") FGameplayAttributeData GrenadeDamage;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Grenade") FGameplayAttributeData GrenadeRadius;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Grenade") FGameplayAttributeData GrenadeCooldown;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Shield") FGameplayAttributeData ShieldStrength;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Shield") FGameplayAttributeData ShieldDuration;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Shield") FGameplayAttributeData ShieldCooldown;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "General") FGameplayAttributeData CritDamage;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "General") FGameplayAttributeData Armor;
};
