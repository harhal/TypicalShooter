// HUD model of the power sources (IPowerSources_Model, power sources R13): the status of every source with charges in
// the owner's inventory (PowerSourceStatus::Build), with a change event fired on the owner's power grid changes (layout,
// charges) and refill starts / ends, on the server and on clients.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "UI/CombatHud/PowerSources_Model.h"
#include "PowerSourcesStatusComponent.generated.h"

class UPowerGridComponent;
class UPowerSourceRefillComponent;

UCLASS(ClassGroup = (PowerGrid), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UPowerSourcesStatusComponent : public UActorComponent, public IPowerSources_Model
{
	GENERATED_BODY()

public:
	UPowerSourcesStatusComponent();

	// IPowerSources_Model
	virtual TArray<FPowerSourceStatus> GetHudPowerSources() const override;
	virtual FHudPowerSourcesChangedDelegate& GetHudPowerSourcesChangedDelegate() override { return ChangedDelegate; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

private:
	void HandleGridChanged(UPowerGridComponent* InGrid);
	void HandleRefillsChanged();

	TWeakObjectPtr<UPowerGridComponent> Grid;
	TWeakObjectPtr<UPowerSourceRefillComponent> Refill;
	FHudPowerSourcesChangedDelegate ChangedDelegate;
};
