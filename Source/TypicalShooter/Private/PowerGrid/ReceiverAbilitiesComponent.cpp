#include "PowerGrid/ReceiverAbilitiesComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "InventoryItem.h"
#include "PowerGrid/PowerGridComponent.h"
#include "PowerGrid/PowerGridFragment.h"
#include "Shooting/AttackAttributeSet.h"
#include "Shooting/AttackGameplayAbility.h"
#include "Weapons/WeaponAbilityComponent.h"

UReceiverAbilitiesComponent::UReceiverAbilitiesComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

TOptional<EAttackSlot> UReceiverAbilitiesComponent::ToAttackSlot(const EReceiverSlot Slot)
{
	return Slot == EReceiverSlot::Weapon ? EAttackSlot::Primary : TOptional<EAttackSlot>();
}

EAttackInputID UReceiverAbilitiesComponent::GetInput(const EReceiverSlot Slot)
{
	switch (Slot)
	{
	case EReceiverSlot::Weapon:  return EAttackInputID::PrimaryAttack;
	case EReceiverSlot::Grenade: return EAttackInputID::Grenade;
	case EReceiverSlot::Shield:  return EAttackInputID::Shield;
	default:                     return EAttackInputID::None;
	}
}

void UReceiverAbilitiesComponent::BeginPlay()
{
	Super::BeginPlay();
	AActor* Owner = GetOwner();
	UPowerGridComponent* Grid = Owner ? Owner->FindComponentByClass<UPowerGridComponent>() : nullptr;
	UAbilitySystemComponent* AscPtr = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Owner);
	if (!Grid || !AscPtr || !Owner->HasAuthority())
	{
		return;
	}
	PowerGrid = Grid;
	Asc = AscPtr;
	GridChangedHandle = Grid->GetPowerGridChangedDelegate().AddUObject(this, &ThisClass::HandleGridChanged);
	Sync();
}

void UReceiverAbilitiesComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UPowerGridComponent* Grid = PowerGrid.Get())
	{
		Grid->GetPowerGridChangedDelegate().Remove(GridChangedHandle);
	}
	for (const EReceiverSlot Slot : ReceiverSlots::GetAll())
	{
		Revoke(Slot);
	}
	Super::EndPlay(EndPlayReason);
}

void UReceiverAbilitiesComponent::HandleGridChanged(UPowerGridComponent* Grid)
{
	Sync();
}

void UReceiverAbilitiesComponent::Sync()
{
	const UPowerGridComponent* Grid = PowerGrid.Get();
	for (const EReceiverSlot Slot : ReceiverSlots::GetAll())
	{
		// Where weapons come from the item builds (ItemUpgrades R3), the grid's weapon slot gives none.
		const bool bYields = Slot == EReceiverSlot::Weapon && GetOwner()->FindComponentByClass<UWeaponAbilityComponent>();
		SyncSlot(Slot, Grid && !bYields ? Grid->GetUsableReceiver(Slot) : nullptr);
	}
}

void UReceiverAbilitiesComponent::SyncSlot(const EReceiverSlot Slot, UInventoryItem* Active)
{
	const FSlotGrant& SlotGrant = Grants[static_cast<int32>(Slot)];
	const bool bUnchanged = Active ? SlotGrant.bGranted && SlotGrant.Receiver.Get() == Active : !SlotGrant.bGranted;
	if (bUnchanged)
	{
		return;
	}
	Revoke(Slot);
	if (Active)
	{
		Grant(Slot, *Active);
	}
}

void UReceiverAbilitiesComponent::Revoke(const EReceiverSlot Slot)
{
	FSlotGrant& SlotGrant = Grants[static_cast<int32>(Slot)];
	UAbilitySystemComponent* AscPtr = Asc.Get();
	if (AscPtr && SlotGrant.Handle.IsValid())
	{
		AscPtr->ClearAbility(SlotGrant.Handle);
	}
	const TOptional<EAttackSlot> AttackSlot = ToAttackSlot(Slot);
	if (AscPtr && SlotGrant.bGranted && AttackSlot.IsSet())
	{
		SetSlotBase(*AscPtr, AttackSlot.GetValue(), {});
	}
	SlotGrant = FSlotGrant();
}

void UReceiverAbilitiesComponent::Grant(const EReceiverSlot Slot, UInventoryItem& Receiver)
{
	FSlotGrant& SlotGrant = Grants[static_cast<int32>(Slot)];
	SlotGrant.Receiver = &Receiver;
	SlotGrant.bGranted = true;
	UAbilitySystemComponent* AscPtr = Asc.Get();
	const FInventoryItemManifest* Manifest = Receiver.GetItemManifest();
	const FPowerGrid_ItemFragment* Fragment = Manifest ? Manifest->GetFragmentOfType<FPowerGrid_ItemFragment>() : nullptr;
	if (!AscPtr || !Fragment)
	{
		return;
	}
	const TOptional<EAttackSlot> AttackSlot = ToAttackSlot(Slot);
	if (AttackSlot.IsSet())
	{
		SetSlotBase(*AscPtr, AttackSlot.GetValue(), Fragment->Receiver.BaseStats);
	}
	const EAttackInputID Input = GetInput(Slot);
	if (!Fragment->Receiver.Ability || Input == EAttackInputID::None)
	{
		return;
	}
	SlotGrant.Handle = AscPtr->GiveAbility(FGameplayAbilitySpec(Fragment->Receiver.Ability, 1, static_cast<int32>(Input), &Receiver));
	// The weapon slot picks the attributes the attack reads.
	const FGameplayAbilitySpec* Spec = AscPtr->FindAbilitySpecFromHandle(SlotGrant.Handle);
	UAttackGameplayAbility* Attack = Spec ? Cast<UAttackGameplayAbility>(Spec->GetPrimaryInstance()) : nullptr;
	if (Attack && AttackSlot.IsSet())
	{
		Attack->Slot = AttackSlot.GetValue();
	}
}

void UReceiverAbilitiesComponent::SetSlotBase(UAbilitySystemComponent& InAsc, const EAttackSlot Slot, const TArray<FAttackStatBonus>& BaseStats)
{
	if (!InAsc.HasAttributeSetForAttribute(UAttackAttributeSet::GetAttribute(Slot, EAttackAttribute::DamagePhysical)))
	{
		return;
	}
	// Neutral defaults first, then the receiver's own values (R5a); effects of items stack on top of the base.
	for (int32 Index = 0; Index < static_cast<int32>(EAttackAttribute::Count); ++Index)
	{
		const EAttackAttribute Attribute = static_cast<EAttackAttribute>(Index);
		InAsc.SetNumericAttributeBase(UAttackAttributeSet::GetAttribute(Slot, Attribute), UAttackAttributeSet::GetDefaultValue(Attribute));
	}
	for (const FAttackStatBonus& Stat : BaseStats)
	{
		InAsc.SetNumericAttributeBase(UAttackAttributeSet::GetAttribute(Slot, Stat.Attribute), Stat.Value);
	}
}
