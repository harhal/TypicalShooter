// What the HUD shows of the heat of the owner's slots (ISlotHeat_Model): puts together the heat, the builds and the weapon in hand.
// On every machine; tells of every change but the even cooling.

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "UI/CombatHud/SlotHeat_Model.h"
#include "SlotHeatStatusComponent.generated.h"

class UActiveWeaponComponent;
class UItemBuildComponent;
class USlotHeatComponent;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API USlotHeatStatusComponent : public UActorComponent, public ISlotHeat_Model
{
	GENERATED_BODY()

public:
	USlotHeatStatusComponent();

	virtual TArray<FHudSlotHeat> GetHudSlotHeats() const override;
	virtual FHudSlotHeatChangedDelegate& GetHudSlotHeatChangedDelegate() override { return ChangedDelegate; }

protected:
	virtual void OnRegister() override;
	virtual void OnUnregister() override;

private:
	/** False if there is nothing to show: nothing works in Slot or it needs neither heat nor anything else. */
	bool Describe(int32 Slot, bool bShowReady, FHudSlotHeat& Out) const;
	/** False if what works in Slot does not heat. */
	bool DescribeHeat(int32 Slot, FHudSlotHeat& Out) const;
	void HandleChanged() { ChangedDelegate.Broadcast(); }
	void HandleBuildsChanged(UItemBuildComponent* ChangedBuilds) { HandleChanged(); }

	TWeakObjectPtr<USlotHeatComponent> Heat;
	TWeakObjectPtr<UItemBuildComponent> Builds;
	TWeakObjectPtr<UActiveWeaponComponent> Weapons;
	FHudSlotHeatChangedDelegate ChangedDelegate;
};
