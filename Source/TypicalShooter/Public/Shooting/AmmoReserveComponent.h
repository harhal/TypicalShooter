// HUD ammo reserve model (IAmmoReserve_Model): the owner's reserve per ammo kind (UAmmoAttributeSet on its ASC); fires
// the change event whenever a reserve attribute changes, on the server and on clients.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "UI/CombatHud/AmmoReserve_Model.h"
#include "AmmoReserveComponent.generated.h"

class UAbilitySystemComponent;
struct FOnAttributeChangeData;

UCLASS(ClassGroup = (Shooting), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UAmmoReserveComponent : public UActorComponent, public IAmmoReserve_Model
{
	GENERATED_BODY()

public:
	UAmmoReserveComponent();

	// IAmmoReserve_Model
	virtual TArray<FHudAmmoReserve> GetHudAmmoReserves() const override;
	virtual FHudAmmoReserveChangedDelegate& GetHudAmmoReserveChangedDelegate() override { return ChangedDelegate; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

private:
	void HandleReserveChanged(const FOnAttributeChangeData& Data);

	TWeakObjectPtr<UAbilitySystemComponent> Asc;
	FHudAmmoReserveChangedDelegate ChangedDelegate;
};
