// Gives the owner the ability of the weapon in hand, bound to the primary attack (ItemUpgrades R3, R16a): the other weapons have
// none. Server only.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayAbilitySpecHandle.h"
#include "WeaponAbilityComponent.generated.h"

class UActiveWeaponComponent;
class UInventoryItem;
class UItemBuildComponent;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UWeaponAbilityComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWeaponAbilityComponent();

protected:
	virtual void OnRegister() override;
	virtual void OnUnregister() override;

private:
	void HandleBuildsChanged(UItemBuildComponent* ChangedBuilds) { Sync(); }
	/** Takes the ability of a weapon that left the hand, gives the one of the weapon that came. */
	void Sync();
	UInventoryItem* FindWeapon() const;

	TWeakObjectPtr<UItemBuildComponent> Builds;
	TWeakObjectPtr<UActiveWeaponComponent> Weapons;
	FDelegateHandle BuildsChangedHandle;
	FDelegateHandle WeaponChangedHandle;

	TWeakObjectPtr<UInventoryItem> Weapon;
	FGameplayAbilitySpecHandle Granted;
};
