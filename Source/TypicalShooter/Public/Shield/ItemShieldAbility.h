// The passive ability of a shield item (ItemUpgrades R23, R51): no button, it works while the item lies in the shield slot. A hit it
// stops becomes heat of the slot instead of a loss of health; jammed, it lets everything through until the slot is cold. It gives
// its owner the item's armor (R30). The item is told of stopped hits, of overheating and of being cold again (R52). Server only.

#pragma once

#include "CoreMinimal.h"
#include "ItemAbilities/ItemAbility.h"
#include "ItemShieldAbility.generated.h"

struct FShotDamage;

UCLASS()
class TYPICALSHOOTER_API UItemShieldAbility : public UItemAbility
{
	GENERATED_BODY()

public:
	/** The one the owner has; null without a shield in the slot. */
	static UItemShieldAbility* FindOn(const UAbilitySystemComponent& Owner);

	/** What passes the shield; the rest heats its slot. */
	FShotDamage Absorb(const FShotDamage& Damage);

	virtual void OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;

protected:
	virtual void OnBuildChanged_Implementation() override;
	virtual void OnRemovedFromSlot_Implementation() override;

private:
	/** The owner's own armor is the one of the item; effects add to it. */
	void SetArmor(float Armor) const;
	void TellBlock(const FShotDamage& Damage, float Stopped);
	void HandleJam(int32 Slot, bool bJammed);

	FDelegateHandle JamHandle;
};
