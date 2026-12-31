// What the HUD shows of the owner's inventory grid (IGridMap_Model): puts together the inventory, its builds, the heat of the slots and the
// NeoPlasma on the owner. On every machine; tells of every change but the even cooling.

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UI/CombatHud/GridMap_Model.h"
#include "GridMapStatusComponent.generated.h"

class UAbilitySystemComponent;
class UItemBuildComponent;
class USlotHeatComponent;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UGridMapStatusComponent : public UActorComponent, public IGridMap_Model
{
	GENERATED_BODY()

public:
	UGridMapStatusComponent();

	virtual FGridMap GetGridMap() const override;
	virtual FSimpleMulticastDelegate& GetGridMapChangedDelegate() override { return ChangedDelegate; }

protected:
	virtual void OnRegister() override;
	virtual void OnUnregister() override;

private:
	void AddSlots(FGridMap& Map) const;
	void HandleChanged() { ChangedDelegate.Broadcast(); }
	void HandleBuildsChanged(UItemBuildComponent* ChangedBuilds) { HandleChanged(); }
	void HandleStatus(const FGameplayTag Tag, int32 Count) { HandleChanged(); }

	TWeakObjectPtr<UItemBuildComponent> Builds;
	TWeakObjectPtr<USlotHeatComponent> Heat;
	TWeakObjectPtr<UAbilitySystemComponent> Asc;
	FDelegateHandle StatusHandle;
	FSimpleMulticastDelegate ChangedDelegate;
};
