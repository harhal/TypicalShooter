#include "ItemAbilities/ItemAbility.h"

#include "AbilitySystemComponent.h"
#include "GameFramework/Pawn.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "InventoryStacks.h"
#include "ItemAbilities/ItemResources.h"
#include "ItemAbilities/ItemTrigger.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/ItemBuildComponent.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "ItemBuild/ItemBuildTags.h"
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
	Host = FindHost(*ActorInfo, Spec.Handle);
	bLinked = Host.IsValid();
	if (UItemBuildComponent* BuildsPtr = Builds.Get())
	{
		BuildsChangedHandle = BuildsPtr->GetBuildsChangedDelegate().AddUObject(this, &ThisClass::HandleBuildsChanged);
	}
	if (UInventoryItem* ItemPtr = Item.Get())
	{
		StateChangedHandle = ItemPtr->GetStateChangedDelegate().AddUObject(this, &ThisClass::HandleItemStateChanged);
	}
	if (USlotHeatComponent* Heat = ItemAbilityLocal::FindHeat(Avatar))
	{
		OverheatHandle = Heat->GetOverheatDelegate().AddUObject(this, &ThisClass::HandleOverheat);
	}
	SyncLinked();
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
	if (USlotHeatComponent* Heat = ItemAbilityLocal::FindHeat(ActorInfo->AvatarActor.Get()))
	{
		Heat->GetOverheatDelegate().Remove(OverheatHandle);
	}
	if (IsOnServer())
	{
		OnRemovedFromSlot();
		if (UAbilitySystemComponent* Asc = ActorInfo->AbilitySystemComponent.Get())
		{
			Linked.Sync(*Asc, {});
		}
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
	if (bLinked)
	{
		return GetUseIndex() != INDEX_NONE ? Host->GetItemSlot() : INDEX_NONE;
	}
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
	return Build ? &Build->Uses[GetUseIndex()].Values : nullptr;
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
		const int32 UseIndex = GetUseIndex();
		for (const FItemBuildUse& Use : Build->Uses)
		{
			if (Use.Parent == UseIndex && Use.Role == Role && Use.Item.IsValid())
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

bool UItemAbility::IsCoolingSomething() const
{
	const USlotHeatComponent* Heat = ItemAbilityLocal::FindHeat(GetAvatarActorFromActorInfo());
	return Heat && Heat->GetActivelyCooledSlot() != INDEX_NONE;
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

UInventoryItem* UItemAbility::FindResource(const FGameplayTag Resource) const
{
	const UInventoryComponent* Inventory = GetInventory();
	const UInventoryItem* ItemPtr = GetItem();
	const int32 Slot = GetItemSlot();
	if (!Inventory || !ItemPtr || Slot == INDEX_NONE)
	{
		return nullptr;
	}
	// A built-in item lies in no cell: it works from the one of its slot.
	const FHhAxialCoord Location = Inventory->GetItemLocation(ItemPtr).Get(Inventory->GetSlotLayout()->Slots[Slot].Location);
	return ItemResources::Find(*Inventory, *ItemPtr, Location, Resource);
}

UInventoryItem* UItemAbility::AbsorbItem(const FGameplayTag Resource)
{
	UInventoryComponent* Inventory = GetInventory();
	UInventoryItem* Found = IsOnServer() && Inventory && !Inventory->IsLocked() ? FindResource(Resource) : nullptr;
	if (Found)
	{
		InventoryStacks::RemoveUnit(*Inventory, *Found);
		Tell(MakeTrigger(ItemTriggerTags::Item_Trigger_Absorbed, 1.f));
	}
	return Found;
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
	return Build ? Build->Uses.FindByPredicate([Upgrade, UseIndex = GetUseIndex()](const FItemBuildUse& Use)
	{
		return Use.Parent == UseIndex && Use.Item == Upgrade;
	}) : nullptr;
}

int32 UItemAbility::GetUseIndex() const
{
	if (!bLinked)
	{
		return GetItemSlot() != INDEX_NONE ? 0 : INDEX_NONE; // the base is the first use
	}
	const UItemAbility* HostPtr = Host.Get();
	const FItemSlotBuild* Build = HostPtr ? HostPtr->GetBuild() : nullptr;
	return Build ? Build->Uses.IndexOfByPredicate([this, HostUse = HostPtr->GetUseIndex()](const FItemBuildUse& Use)
	{
		return Use.Parent == HostUse && Use.Role == ItemBuildTags::Item_Role_Weapon && Use.Item == Item;
	}) : INDEX_NONE;
}

UItemAbility* UItemAbility::FindHost(const FGameplayAbilityActorInfo& ActorInfo, const FGameplayAbilitySpecHandle& Handle) const
{
	if (const UAbilitySystemComponent* Asc = ActorInfo.AbilitySystemComponent.Get())
	{
		for (const FGameplayAbilitySpec& Spec : Asc->GetActivatableAbilities())
		{
			UItemAbility* Ability = Cast<UItemAbility>(Spec.GetPrimaryInstance());
			if (Ability && Ability->Linked.Contains(Handle))
			{
				return Ability;
			}
		}
	}
	return nullptr;
}

void UItemAbility::SyncLinked()
{
	if (UAbilitySystemComponent* Asc = GetAbilitySystemComponentFromActorInfo())
	{
		Linked.Sync(*Asc, GetUpgrades(ItemBuildTags::Item_Role_Weapon));
	}
}

int32 UItemAbility::FireLinked(UInventoryItem* Weapon, const FVector& Location, const TArray<FVector>& Directions, AActor* Ignored)
{
	UAbilitySystemComponent* Asc = IsOnServer() ? GetAbilitySystemComponentFromActorInfo() : nullptr;
	UItemAbility* Ability = Asc && FindUpgrade(Weapon) ? Linked.Find(*Asc, Weapon) : nullptr;
	return Ability ? Ability->FireFrom(Location, Directions, Ignored) : 0;
}

int32 UItemAbility::FireFrom_Implementation(const FVector& Location, const TArray<FVector>& Directions, AActor* Ignored)
{
	return 0;
}

TArray<FVector> UItemAbility::GetDirectionsAround(const FVector& Axis, const int32 Count)
{
	FVector First;
	FVector Second;
	(Axis.IsNearlyZero() ? FVector::UpVector : Axis.GetSafeNormal()).FindBestAxisVectors(First, Second);
	TArray<FVector> Directions;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const double Angle = UE_DOUBLE_TWO_PI * Index / Count;
		Directions.Add(First * FMath::Cos(Angle) + Second * FMath::Sin(Angle));
	}
	return Directions;
}

void UItemAbility::HandleBuildsChanged(UItemBuildComponent* ChangedBuilds)
{
	SyncLinked();
	// An item taken out of its slot loses the ability: OnRemovedFromSlot tells it.
	if (GetItemSlot() != INDEX_NONE)
	{
		OnBuildChanged();
	}
}

void UItemAbility::HandleOverheat(const int32 Slot, const float LostHeat)
{
	if (!bLinked && Slot == GetItemSlot()) // the item in the slot decides, not the weapons linked to it
	{
		Tell(MakeTrigger(ItemTriggerTags::Item_Trigger_Overheat, LostHeat));
	}
}

FItemTrigger UItemAbility::MakeTrigger(const FGameplayTag& Kind, const float Amount) const
{
	const AActor* Avatar = GetAvatarActorFromActorInfo();
	const APawn* Pawn = Cast<APawn>(Avatar);
	FItemTrigger Trigger;
	Trigger.Kind = Kind;
	Trigger.Location = Avatar->GetActorLocation();
	Trigger.Direction = Pawn ? Pawn->GetBaseAimRotation().Vector() : Avatar->GetActorForwardVector();
	Trigger.Amount = Amount;
	return Trigger;
}

void UItemAbility::Tell(const FItemTrigger& Trigger)
{
	if (IsOnServer() && GetItemSlot() != INDEX_NONE)
	{
		OnTrigger(Trigger);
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
