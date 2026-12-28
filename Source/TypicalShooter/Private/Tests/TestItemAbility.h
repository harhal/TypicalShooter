// Test-only item abilities: one counts the events it gets, one shoots the test projectile.

#pragma once

#include "ItemAbilities/ItemAbility.h"
#include "ItemAbilities/ItemAttackAbility.h"
#include "NativeGameplayTags.h"
#include "Weapons/WeaponCoolingAbility.h"
#include "TestItemAbility.generated.h"

namespace TestItemTags
{
	/** A number the ability keeps in its item. */
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State);
}

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API UTestItemAbility : public UItemAbility
{
	GENERATED_BODY()

public:
	int32 BuildChanges = 0;
	int32 StateChanges = 0;
	int32 Removals = 0;

protected:
	virtual void OnBuildChanged_Implementation() override { ++BuildChanges; }
	virtual void OnItemStateChanged_Implementation() override { ++StateChanges; }
	virtual void OnRemovedFromSlot_Implementation() override { ++Removals; }
};

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API UTestItemAttackAbility : public UItemAttackAbility
{
	GENERATED_BODY()

public:
	UTestItemAttackAbility(); // explosions without a falloff
};

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API UTestWeaponCoolingAbility : public UWeaponCoolingAbility
{
	GENERATED_BODY()

public:
	UTestWeaponCoolingAbility() { ActiveCooling = 40.f; }
};
