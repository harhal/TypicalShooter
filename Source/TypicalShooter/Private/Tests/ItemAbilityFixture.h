// An inventory with slots whose owner has abilities and heat, for the tests of item abilities.

#pragma once

#include "Tests/ItemBuildSlotsFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "Tests/TestItemAbility.h"
#include "Weapons/WeaponHeatComponent.h"

namespace ItemBuildFixture
{
	/** BuiltIn is the weapon of the empty slot; Give hands an item's ability to the owner. */
	struct FAbilityFixture : FBuildsFixture
	{
		UAbilitySystemComponent* Asc = nullptr;
		UWeaponHeatComponent* Heat = nullptr;

		explicit FAbilityFixture(const FItem& BuiltIn) : FBuildsFixture(BuiltIn)
		{
			Heat = NewObject<UWeaponHeatComponent>(Actor, TEXT("Heat"));
			Heat->RegisterComponent();
			Asc = NewObject<UAbilitySystemComponent>(Actor, TEXT("Abilities"));
			Asc->RegisterComponent();
			Asc->InitAbilityActorInfo(Actor, Actor);
		}

		UTestItemAbility* Give(UInventoryItem* Item) const
		{
			const FGameplayAbilitySpecHandle Handle = Asc->GiveAbility(FGameplayAbilitySpec(UTestItemAbility::StaticClass(), 1, INDEX_NONE, Item));
			return Cast<UTestItemAbility>(Asc->FindAbilitySpecFromHandle(Handle)->GetPrimaryInstance());
		}
	};
}

#endif
