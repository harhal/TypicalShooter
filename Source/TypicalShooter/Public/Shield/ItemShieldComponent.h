// The shield of the item in the shield slot (ItemUpgrades R23): works by itself, no button. A hit it stops becomes heat of the slot
// instead of a loss of health; overheated, it lets everything through until the slot is cold. It gives its owner the item's armor (R30).
// Server only: the heat and the armor are replicated by their owners.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ItemShieldComponent.generated.h"

class UItemBuildComponent;
struct FItemBuildValues;
struct FShotDamage;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UItemShieldComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UItemShieldComponent();

	/** What passes the shield; the rest heats its slot. */
	FShotDamage Absorb(const FShotDamage& Damage);

protected:
	virtual void OnRegister() override;
	virtual void OnUnregister() override;
	virtual void BeginPlay() override;

private:
	void HandleBuildsChanged(UItemBuildComponent* ChangedBuilds) { UpdateArmor(); }
	/** The owner's own armor is the one of the item; effects add to it. */
	void UpdateArmor() const;
	/** The shield slot of the inventory, INDEX_NONE without one. */
	int32 FindSlot() const;
	/** Null if no shield works in Slot. */
	const FItemBuildValues* GetValues(int32 Slot) const;

	TWeakObjectPtr<UItemBuildComponent> Builds;
	FDelegateHandle BuildsChangedHandle;
};
