// The passive ability of a rebirth item (ItemUpgrades R25, R25a, R51): a hit that would kill the owner leaves the item's share of the
// health instead. It costs the whole heat of the slot, the next one has to wait till it is cold; or an item at a port, if the
// ability has a Resource. The item is told of it right after the hit (R52). Decided on the server.

#pragma once

#include "CoreMinimal.h"
#include "ItemAbilities/ItemAbility.h"
#include "ItemRebirthAbility.generated.h"

UCLASS()
class TYPICALSHOOTER_API UItemRebirthAbility : public UItemAbility
{
	GENERATED_BODY()

public:
	/** A lethal hit now would not kill. Clients may ask too. */
	UFUNCTION(BlueprintPure, Category = "Rebirth")
	bool IsReady() const;

	virtual FGameplayTag GetNeededResource() const override { return Resource; }
	virtual void OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;

protected:
	/** Absorbed at a port of the item for every rebirth (FItemPort::Resource); empty = the slot heats up to its limit instead. */
	UPROPERTY(EditDefaultsOnly, Category = "Rebirth", meta = (Categories = "Item.Kind"))
	FGameplayTag Resource;

	virtual void OnRemovedFromSlot_Implementation() override;

private:
	/** The health the owner goes on with, 0 = dies. */
	float TryRebirth();
	/** What the item gives now. */
	float GetRebirthHealth() const;
};
