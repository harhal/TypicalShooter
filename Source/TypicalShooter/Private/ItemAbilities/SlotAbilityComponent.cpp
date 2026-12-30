#include "ItemAbilities/SlotAbilityComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "InventoryItem.h"
#include "InventoryComponent.h"
#include "ItemBuild/ItemBuildComponent.h"
#include "ItemBuild/ItemBuildFragment.h"

namespace SlotAbilityLocal
{
	TSubclassOf<UGameplayAbility> GetAbility(const UInventoryItem* Item)
	{
		const FInventoryItemManifest* Manifest = Item ? Item->GetItemManifest() : nullptr;
		const FItemBuild_ItemFragment* Fragment = Manifest ? Manifest->GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
		return Fragment ? Fragment->Ability : nullptr;
	}
}

USlotAbilityComponent::USlotAbilityComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void USlotAbilityComponent::OnRegister()
{
	Super::OnRegister();
	Builds = GetOwner() ? GetOwner()->FindComponentByClass<UItemBuildComponent>() : nullptr;
	if (Builds.IsValid())
	{
		BuildsChangedHandle = Builds->GetBuildsChangedDelegate().AddUObject(this, &ThisClass::HandleBuildsChanged);
	}
}

void USlotAbilityComponent::OnUnregister()
{
	if (Builds.IsValid())
	{
		Builds->GetBuildsChangedDelegate().Remove(BuildsChangedHandle);
	}
	Super::OnUnregister();
}

void USlotAbilityComponent::AddBasicAbility(const FGameplayTag& Role, const TSubclassOf<UGameplayAbility> Ability,
	const int32 InputId, const bool bRequiresOpenArea)
{
	FSlotAbility& Slot = Slots.AddDefaulted_GetRef();
	Slot.Role = Role;
	Slot.Basic = Ability;
	Slot.InputId = InputId;
	Slot.bRequiresOpenArea = bRequiresOpenArea;
	Update(Slot);
}

void USlotAbilityComponent::HandleBuildsChanged(UItemBuildComponent* ChangedBuilds)
{
	for (FSlotAbility& Slot : Slots)
	{
		Update(Slot);
	}
}

UInventoryItem* USlotAbilityComponent::FindItem(const FGameplayTag& Role) const
{
	const FItemSlotBuild* Build = Builds.IsValid() ? Builds->GetSlotBuild(Builds->FindSlot(Role)) : nullptr;
	UInventoryItem* Item = Build ? Build->GetBase() : nullptr;
	return SlotAbilityLocal::GetAbility(Item) ? Item : nullptr;
}

void USlotAbilityComponent::Update(FSlotAbility& Slot) const
{
	AActor* Owner = GetOwner();
	UAbilitySystemComponent* Asc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Owner);
	UInventoryItem* Item = FindItem(Slot.Role);
	const int32 SlotIndex = Builds.IsValid() ? Builds->FindSlot(Slot.Role) : INDEX_NONE;
	const UInventoryComponent* Inventory = Builds.IsValid() ? Builds->GetInventory() : nullptr;
	const bool bAreaOpen = Inventory && Inventory->IsAreaOpen(SlotIndex);
	const bool bSame = Slot.Granted.IsValid() && Slot.Source.Get() == Item && !Slot.Source.IsStale()
		&& (!Slot.bRequiresOpenArea || bAreaOpen);
	if (!Asc || !Owner->HasAuthority() || bSame)
	{
		return;
	}
	if (Slot.Granted.IsValid())
	{
		Asc->ClearAbility(Slot.Granted);
		Slot.Granted = FGameplayAbilitySpecHandle();
	}
	Slot.Source = Item;
	const TSubclassOf<UGameplayAbility> Ability = Item ? SlotAbilityLocal::GetAbility(Item)
		: (Slot.bRequiresOpenArea && !bAreaOpen ? nullptr : Slot.Basic);
	if (Ability)
	{
		UObject* Source = Item ? static_cast<UObject*>(Item) : Owner;
		Slot.Granted = Asc->GiveAbility(FGameplayAbilitySpec(Ability, 1, Slot.InputId, Source));
	}
}
