#include "ItemAbilities/LinkedAbilities.h"

#include "AbilitySystemComponent.h"
#include "InventoryItem.h"
#include "ItemAbilities/ItemAbility.h"
#include "ItemBuild/ItemBuildFragment.h"

namespace LinkedAbilitiesLocal
{
	TSubclassOf<UGameplayAbility> GetAbility(const UInventoryItem* Weapon)
	{
		const FInventoryItemManifest* Manifest = Weapon ? Weapon->GetItemManifest() : nullptr;
		const FItemBuild_ItemFragment* Fragment = Manifest ? Manifest->GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
		return Fragment && Fragment->Ability && Fragment->Ability->IsChildOf<UItemAbility>() ? Fragment->Ability : nullptr;
	}
}

void FLinkedAbilities::Sync(UAbilitySystemComponent& Asc, const TConstArrayView<UInventoryItem*> Weapons)
{
	for (int32 Index = Links.Num() - 1; Index >= 0; --Index)
	{
		if (!Weapons.Contains(Links[Index].Weapon.Get()))
		{
			const FGameplayAbilitySpecHandle Handle = Links[Index].Handle;
			Links.RemoveAt(Index);
			Asc.ClearAbility(Handle);
		}
	}
	for (UInventoryItem* Weapon : Weapons)
	{
		const TSubclassOf<UGameplayAbility> Ability = LinkedAbilitiesLocal::GetAbility(Weapon);
		if (Ability && !Links.ContainsByPredicate([Weapon](const FLink& Link) { return Link.Weapon == Weapon; }))
		{
			const FGameplayAbilitySpec Spec(Ability, 1, INDEX_NONE, Weapon);
			Links.Add({ Weapon, Spec.Handle }); // first: the new ability looks for its host at once
			Asc.GiveAbility(Spec);
		}
	}
}

bool FLinkedAbilities::Contains(const FGameplayAbilitySpecHandle& Handle) const
{
	return Links.ContainsByPredicate([&Handle](const FLink& Link) { return Link.Handle == Handle; });
}

UItemAbility* FLinkedAbilities::Find(UAbilitySystemComponent& Asc, const UInventoryItem* Weapon) const
{
	const FLink* Found = Weapon ? Links.FindByPredicate([Weapon](const FLink& Link) { return Link.Weapon == Weapon; }) : nullptr;
	const FGameplayAbilitySpec* Spec = Found ? Asc.FindAbilitySpecFromHandle(Found->Handle) : nullptr;
	return Spec ? Cast<UItemAbility>(Spec->GetPrimaryInstance()) : nullptr;
}
