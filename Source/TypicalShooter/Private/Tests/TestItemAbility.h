// Test-only item abilities: one counts the events it gets, one shoots the test projectile. And a curse that leaves a trace.

#pragma once

#include "Curses/CurseBehavior.h"
#include "GameLoop/ItemRebirthAbility.h"
#include "ItemAbilities/ItemAbility.h"
#include "ItemAbilities/ItemAttackAbility.h"
#include "ItemAbilities/ItemTrigger.h"
#include "Items/ItemTags.h"
#include "NativeGameplayTags.h"
#include "Shield/ShieldCoolingAbility.h"
#include "Weapons/WeaponCoolingAbility.h"
#include "TestItemAbility.generated.h"

namespace TestItemTags
{
	/** A number the ability keeps in its item. */
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State);
}

/** Every stopped hit leaves a tag on the owner of the shield. */
USTRUCT(meta = (Hidden))
struct TYPICALSHOOTER_API FTestShieldCurse : public FCurseBehavior
{
	GENERATED_BODY()

	virtual void OnShieldBlock(AActor& Owner) const override { Owner.Tags.Add(TEXT("Blocked")); }
};

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API UTestItemAbility : public UItemAbility
{
	GENERATED_BODY()

public:
	int32 BuildChanges = 0;
	int32 StateChanges = 0;
	int32 Removals = 0;
	TArray<FItemTrigger> Triggers;

protected:
	virtual void OnBuildChanged_Implementation() override { ++BuildChanges; }
	virtual void OnItemStateChanged_Implementation() override { ++StateChanges; }
	virtual void OnRemovedFromSlot_Implementation() override { ++Removals; }
	virtual void OnTrigger_Implementation(const FItemTrigger& Trigger) override { Triggers.Add(Trigger); }
};

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API UTestItemAttackAbility : public UItemAttackAbility
{
	GENERATED_BODY()

public:
	UTestItemAttackAbility(); // explosions without a falloff

	TArray<FItemTrigger> Triggers;
	/** Of every weapon linked to it, around the hit; it takes their heat. */
	int32 LinkedShotsPerHit = 0;

protected:
	virtual void OnTrigger_Implementation(const FItemTrigger& Trigger) override;
};

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API UTestWeaponCoolingAbility : public UWeaponCoolingAbility
{
	GENERATED_BODY()

public:
	UTestWeaponCoolingAbility() { ActiveCooling = 40.f; }
};

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API UTestShieldCoolingAbility : public UShieldCoolingAbility
{
	GENERATED_BODY()

public:
	UTestShieldCoolingAbility() { ActiveCooling = 40.f; }
};

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API UTestSoulRebirthAbility : public UItemRebirthAbility
{
	GENERATED_BODY()

public:
	UTestSoulRebirthAbility() { Resource = ItemTags::Item_Kind_Soul; }
};
