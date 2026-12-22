// Parameters of the attack slots as GAS attributes. Items change them with gameplay effects.
// One set holds all slots (Primary_* / Alternate_*): GAS can't tell two instances of one set class apart.
// Access attributes generically with GetAttribute(Slot, Attribute).

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "AttributeSet.h"
#include "Shooting/AttackTypes.h"
#include "AttackAttributeSet.generated.h"

UCLASS()
class TYPICALSHOOTER_API UAttackAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UAttackAttributeSet();

	/** Attribute of a slot's parameter (invalid for EAttackAttribute::Count). */
	static FGameplayAttribute GetAttribute(EAttackSlot Slot, EAttackAttribute Attribute);

	/** Reads all parameters of Slot from Asc, clamped (R3). */
	static FAttackStats ReadStats(const UAbilitySystemComponent& Asc, EAttackSlot Slot);

	/** Resolves all parameters from raw values, clamped (R3): what ReadStats does with the attributes. */
	static FAttackStats ResolveStats(TFunctionRef<float(EAttackAttribute)> GetValue);

	/** Clamps a parameter value. */
	static float ClampValue(EAttackAttribute Attribute, float Value);

	/** Neutral value of a parameter: what a slot has without a working receiver (power grid R5a). */
	static float GetDefaultValue(EAttackAttribute Attribute);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;

	// --- Primary ---
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Primary") FGameplayAttributeData Primary_FireStartDistance;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Primary") FGameplayAttributeData Primary_FireEndDistance;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Primary") FGameplayAttributeData Primary_PatternScale;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Primary") FGameplayAttributeData Primary_ShotsPerBurst;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Primary") FGameplayAttributeData Primary_ShotInterval;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Primary") FGameplayAttributeData Primary_BurstInterval;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Primary") FGameplayAttributeData Primary_ProjectileSpeed;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Primary") FGameplayAttributeData Primary_GravityScale;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Primary") FGameplayAttributeData Primary_DamageLoss;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Primary") FGameplayAttributeData Primary_RecoilPitch;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Primary") FGameplayAttributeData Primary_RecoilYaw;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Primary") FGameplayAttributeData Primary_SpreadPerShot;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Primary") FGameplayAttributeData Primary_SpreadMax;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Primary") FGameplayAttributeData Primary_SpreadRecovery;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Primary") FGameplayAttributeData Primary_DamagePhysical;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Primary") FGameplayAttributeData Primary_DamageAcid;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Primary") FGameplayAttributeData Primary_DamageElectric;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Primary") FGameplayAttributeData Primary_DamagePlasma;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Primary") FGameplayAttributeData Primary_DamageIce;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Primary") FGameplayAttributeData Primary_DamageRadiation;

	// --- Alternate ---
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Alternate") FGameplayAttributeData Alternate_FireStartDistance;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Alternate") FGameplayAttributeData Alternate_FireEndDistance;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Alternate") FGameplayAttributeData Alternate_PatternScale;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Alternate") FGameplayAttributeData Alternate_ShotsPerBurst;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Alternate") FGameplayAttributeData Alternate_ShotInterval;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Alternate") FGameplayAttributeData Alternate_BurstInterval;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Alternate") FGameplayAttributeData Alternate_ProjectileSpeed;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Alternate") FGameplayAttributeData Alternate_GravityScale;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Alternate") FGameplayAttributeData Alternate_DamageLoss;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Alternate") FGameplayAttributeData Alternate_RecoilPitch;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Alternate") FGameplayAttributeData Alternate_RecoilYaw;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Alternate") FGameplayAttributeData Alternate_SpreadPerShot;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Alternate") FGameplayAttributeData Alternate_SpreadMax;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Alternate") FGameplayAttributeData Alternate_SpreadRecovery;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Alternate") FGameplayAttributeData Alternate_DamagePhysical;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Alternate") FGameplayAttributeData Alternate_DamageAcid;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Alternate") FGameplayAttributeData Alternate_DamageElectric;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Alternate") FGameplayAttributeData Alternate_DamagePlasma;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Alternate") FGameplayAttributeData Alternate_DamageIce;
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "Alternate") FGameplayAttributeData Alternate_DamageRadiation;


private:
	void ClampAttribute(const FGameplayAttribute& Attribute, float& NewValue) const;
};
