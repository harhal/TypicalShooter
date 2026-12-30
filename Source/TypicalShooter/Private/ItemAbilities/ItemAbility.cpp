#include "ItemAbilities/ItemAbility.h"

#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "ItemAbilities/ItemTrigger.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/ItemBuildComponent.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "ItemBuild/SlotHeatComponent.h"

namespace ItemAbilityLocal
{
	USlotHeatComponent* FindHeat(const AActor* Avatar)
	{
		return Avatar ? Avatar->FindComponentByClass<USlotHeatComponent>() : nullptr;
	}
}

UItemAbility::UItemAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
}

void UItemAbility::OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	Super::OnGiveAbility(ActorInfo, Spec);
	const AActor* Avatar = GetAvatarActorFromActorInfo();
	Item = Cast<UInventoryItem>(Spec.SourceObject.Get());
	Builds = Avatar ? Avatar->FindComponentByClass<UItemBuildComponent>() : nullptr;
	if (!IsOnServer())
	{
		return;
	}
	if (UItemBuildComponent* BuildsPtr = Builds.Get())
	{
		BuildsChangedHandle = BuildsPtr->GetBuildsChangedDelegate().AddUObject(this, &ThisClass::HandleBuildsChanged);
	}
	if (UInventoryItem* ItemPtr = Item.Get())
	{
		StateChangedHandle = ItemPtr->GetStateChangedDelegate().AddUObject(this, &ThisClass::HandleItemStateChanged);
	}
}

void UItemAbility::OnRemoveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	if (UItemBuildComponent* BuildsPtr = Builds.Get())
	{
		BuildsPtr->GetBuildsChangedDelegate().Remove(BuildsChangedHandle);
	}
	if (UInventoryItem* ItemPtr = Item.Get())
	{
		ItemPtr->GetStateChangedDelegate().Remove(StateChangedHandle);
	}
	if (IsOnServer())
	{
		OnRemovedFromSlot();
	}
	Super::OnRemoveAbility(ActorInfo, Spec);
}

UInventoryItem* UItemAbility::GetItem() const
{
	UInventoryItem* Known = Item.Get();
	return Known ? Known : Cast<UInventoryItem>(GetSourceObject(CurrentSpecHandle, CurrentActorInfo));
}

int32 UItemAbility::GetItemSlot() const
{
	const UItemBuildComponent* BuildsPtr = Builds.Get();
	const UInventoryItem* ItemPtr = GetItem();
	return BuildsPtr && ItemPtr ? BuildsPtr->GetSlotBuilds().IndexOfByPredicate([ItemPtr](const FItemSlotBuild& Build)
	{
		return Build.GetBase() == ItemPtr;
	}) : INDEX_NONE;
}

const FItemBuildValues* UItemAbility::GetBuildValues() const
{
	const FItemSlotBuild* Build = GetBuild();
	return Build ? Build->GetValues() : nullptr;
}

float UItemAbility::GetItemProperty(const FGameplayTag Property) const
{
	const FItemBuildValues* Values = GetBuildValues();
	return Values ? Values->Get(Property) : 0.f;
}

bool UItemAbility::HasItemTrait(const FGameplayTag Trait) const
{
	const FItemBuildValues* Values = GetBuildValues();
	return Values && Values->HasTrait(Trait);
}

TArray<UInventoryItem*> UItemAbility::GetUpgrades(const FGameplayTag Role) const
{
	TArray<UInventoryItem*> Upgrades;
	if (const FItemSlotBuild* Build = GetBuild())
	{
		for (const FItemBuildUse& Use : Build->Uses)
		{
			// The base is the first use: its upgrades have the parent 0.
			if (Use.Parent == 0 && Use.Role == Role && Use.Item.IsValid())
			{
				Upgrades.Add(Use.Item.Get());
			}
		}
	}
	return Upgrades;
}

float UItemAbility::GetUpgradeProperty(const UInventoryItem* Upgrade, const FGameplayTag Property) const
{
	const FItemBuildUse* Use = FindUpgrade(Upgrade);
	return Use ? Use->Values.Get(Property) : 0.f;
}

UInventoryItem* UItemAbility::GetItemInSlot(const int32 Slot) const
{
	const FItemSlotBuild* Build = Builds.IsValid() ? Builds->GetSlotBuild(Slot) : nullptr;
	return Build ? Build->GetBase() : nullptr;
}

TArray<UInventoryItem*> UItemAbility::GetNeighbors() const
{
	const UInventoryComponent* Inventory = GetInventory();
	const UInventorySlotLayout* Layout = Inventory ? Inventory->GetSlotLayout() : nullptr;
	const int32 Slot = GetItemSlot();
	return Layout && Layout->Slots.IsValidIndex(Slot) ? Inventory->GetNeighborItems(Layout->Slots[Slot].Location) : TArray<UInventoryItem*>();
}

TArray<UInventoryItem*> UItemAbility::FindItems(const FGameplayTag RoleOrTrait) const
{
	TArray<UInventoryItem*> Found;
	if (const UInventoryComponent* Inventory = GetInventory())
	{
		for (const TPair<UInventoryItem*, FHhAxialCoord>& Placed : Inventory->GetPlacedItems())
		{
			const FInventoryItemManifest* Manifest = Placed.Key->GetItemManifest();
			const FItemBuild_ItemFragment* Fragment = Manifest ? Manifest->GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
			if (Fragment && (Fragment->HasRole(RoleOrTrait) || Fragment->Traits.HasTagExact(RoleOrTrait)))
			{
				Found.Add(Placed.Key);
			}
		}
	}
	return Found;
}

float UItemAbility::GetItemState(const FGameplayTag Key) const
{
	const UInventoryItem* ItemPtr = GetItem();
	return ItemPtr ? ItemPtr->GetStateValue(Key) : 0.f;
}

bool UItemAbility::SetItemState(const FGameplayTag Key, const float Value)
{
	UInventoryItem* ItemPtr = Item.Get();
	if (!ItemPtr || !Key.IsValid() || !IsOnServer())
	{
		return false;
	}
	ItemPtr->SetStateValue(Key, Value);
	return true;
}

bool UItemAbility::AddHeat(const float Amount)
{
	USlotHeatComponent* Heat = ItemAbilityLocal::FindHeat(GetAvatarActorFromActorInfo());
	return Heat && Heat->AddHeat(GetItemSlot(), Amount);
}

bool UItemAbility::IsJammed() const
{
	const USlotHeatComponent* Heat = ItemAbilityLocal::FindHeat(GetAvatarActorFromActorInfo());
	return Heat && Heat->IsJammed(GetItemSlot());
}

bool UItemAbility::IsActivelyCooled() const
{
	const USlotHeatComponent* Heat = ItemAbilityLocal::FindHeat(GetAvatarActorFromActorInfo());
	return Heat && Heat->GetActivelyCooledSlot() != INDEX_NONE && Heat->GetActivelyCooledSlot() == GetItemSlot();
}

bool UItemAbility::ConsumeItem(UInventoryItem* Consumed)
{
	UInventoryComponent* Inventory = GetInventory();
	return Inventory && Inventory->DestroyItem(Consumed);
}

bool UItemAbility::IsOnServer() const
{
	const AActor* Avatar = GetAvatarActorFromActorInfo();
	return Avatar && Avatar->HasAuthority();
}

UInventoryComponent* UItemAbility::GetInventory() const
{
	return Builds.IsValid() ? Builds->GetInventory() : nullptr;
}

const FItemSlotBuild* UItemAbility::GetBuild() const
{
	return Builds.IsValid() ? Builds->GetSlotBuild(GetItemSlot()) : nullptr;
}

const FItemBuildUse* UItemAbility::FindUpgrade(const UInventoryItem* Upgrade) const
{
	const FItemSlotBuild* Build = Upgrade ? GetBuild() : nullptr;
	return Build ? Build->Uses.FindByPredicate([Upgrade](const FItemBuildUse& Use) { return Use.Parent == 0 && Use.Item == Upgrade; }) : nullptr;
}

void UItemAbility::HandleBuildsChanged(UItemBuildComponent* ChangedBuilds)
{
	// An item taken out of its slot loses the ability: OnRemovedFromSlot tells it.
	if (GetItemSlot() != INDEX_NONE)
	{
		OnBuildChanged();
	}
}

void UItemAbility::HandleItemStateChanged()
{
	OnItemStateChanged();
}

void UItemAbility::OnBuildChanged_Implementation()
{
}

void UItemAbility::OnTrigger_Implementation(const FItemTrigger& Trigger)
{
}

void UItemAbility::OnItemStateChanged_Implementation()
{
}

void UItemAbility::OnRemovedFromSlot_Implementation()
{
}
