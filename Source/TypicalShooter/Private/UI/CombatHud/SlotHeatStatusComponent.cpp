#include "UI/CombatHud/SlotHeatStatusComponent.h"

#include "GameFramework/Actor.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "ItemAbilities/ItemAbility.h"
#include "ItemAbilities/ItemAttackStats.h"
#include "ItemAbilities/ItemResources.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/ItemBuildComponent.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "ItemBuild/ItemBuildSettings.h"
#include "ItemBuild/ItemBuildTags.h"
#include "ItemBuild/SlotHeatComponent.h"
#include "UI/CombatHud/CombatHudSettings.h"
#include "Weapons/ActiveWeaponComponent.h"

namespace SlotHeatStatusLocal
{
	/** What the item absorbs to work; empty if it needs no such thing. */
	FGameplayTag GetNeededResource(const UInventoryItem& Item)
	{
		const FInventoryItemManifest* Manifest = Item.GetItemManifest();
		const FItemBuild_ItemFragment* Fragment = Manifest ? Manifest->GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
		const UItemAbility* Ability = Fragment ? Cast<UItemAbility>(Fragment->Ability.GetDefaultObject()) : nullptr;
		return Ability ? Ability->GetNeededResource() : FGameplayTag();
	}

	/** Base works in Slot of Builds; a built-in item lies in no cell. */
	bool HasResource(const UInventoryItem& Base, const FGameplayTag& Resource, const UItemBuildComponent& Builds, const int32 Slot)
	{
		const UInventoryComponent* Inventory = Builds.GetOwner()->FindComponentByClass<UInventoryComponent>();
		return Inventory && ItemResources::Find(*Inventory, Base,
			Inventory->GetItemLocation(&Base).Get(Inventory->GetSlotLayout()->Slots[Slot].Location), Resource);
	}

	/** Only the slots cooled by a button can overheat (R20a). */
	bool HasCoolingButton(const UItemBuildComponent& Builds, const int32 Slot)
	{
		const FGameplayTag Role = Builds.GetOwner()->FindComponentByClass<UInventoryComponent>()->GetSlotLayout()->Slots[Slot].Role;
		return Role == ItemBuildTags::Item_Role_Weapon || Role == ItemBuildTags::Item_Role_Shield;
	}
}

USlotHeatStatusComponent::USlotHeatStatusComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void USlotHeatStatusComponent::OnRegister()
{
	Super::OnRegister();
	const AActor* Owner = GetOwner();
	Heat = Owner ? Owner->FindComponentByClass<USlotHeatComponent>() : nullptr;
	Builds = Owner ? Owner->FindComponentByClass<UItemBuildComponent>() : nullptr;
	Weapons = Owner ? Owner->FindComponentByClass<UActiveWeaponComponent>() : nullptr;
	if (USlotHeatComponent* HeatPtr = Heat.Get())
	{
		HeatPtr->GetChangedDelegate().AddUObject(this, &ThisClass::HandleChanged);
	}
	if (UItemBuildComponent* BuildsPtr = Builds.Get())
	{
		BuildsPtr->GetBuildsChangedDelegate().AddUObject(this, &ThisClass::HandleBuildsChanged);
	}
	if (UActiveWeaponComponent* WeaponsPtr = Weapons.Get())
	{
		WeaponsPtr->GetChangedDelegate().AddUObject(this, &ThisClass::HandleChanged);
	}
}

void USlotHeatStatusComponent::OnUnregister()
{
	if (USlotHeatComponent* HeatPtr = Heat.Get())
	{
		HeatPtr->GetChangedDelegate().RemoveAll(this);
	}
	if (UItemBuildComponent* BuildsPtr = Builds.Get())
	{
		BuildsPtr->GetBuildsChangedDelegate().RemoveAll(this);
	}
	if (UActiveWeaponComponent* WeaponsPtr = Weapons.Get())
	{
		WeaponsPtr->GetChangedDelegate().RemoveAll(this);
	}
	Super::OnUnregister();
}

TArray<FHudSlotHeat> USlotHeatStatusComponent::GetHudSlotHeats() const
{
	TArray<FHudSlotHeat> Result;
	if (!Heat.IsValid() || !Builds.IsValid() || !Weapons.IsValid())
	{
		return Result;
	}
	const UCombatHudSettings& Settings = UCombatHudSettings::Get();
	const TArray<int32> WeaponSlots = Weapons->GetWeaponSlots();
	for (int32 Position = 0; Position < WeaponSlots.Num(); ++Position)
	{
		FHudSlotHeat Weapon;
		if (Describe(WeaponSlots[Position], false, Weapon))
		{
			Weapon.Name = FText::Format(Settings.WeaponHeatFormat, Position + 1); // the number of its key
			Weapon.bActive = WeaponSlots[Position] == Weapons->GetActiveSlot();
			Result.Add(MoveTemp(Weapon));
		}
	}
	for (const FHudSlotRow& Row : Settings.SlotRows)
	{
		FHudSlotHeat Other;
		if (Describe(Builds->FindSlot(Row.Role), Row.bShowReady, Other))
		{
			Other.Name = Row.Name;
			Result.Add(MoveTemp(Other));
		}
	}
	return Result;
}

bool USlotHeatStatusComponent::Describe(const int32 Slot, const bool bShowReady, FHudSlotHeat& Out) const
{
	const FItemSlotBuild* Build = Builds->GetSlotBuild(Slot);
	const FItemBuildValues* Values = Build ? Build->GetValues() : nullptr;
	if (!Values)
	{
		return false;
	}
	const UCombatHudSettings& Settings = UCombatHudSettings::Get();
	const FGameplayTag Resource = SlotHeatStatusLocal::GetNeededResource(*Build->GetBase());
	const bool bHasResource = !Resource.IsValid() || SlotHeatStatusLocal::HasResource(*Build->GetBase(), Resource, *Builds, Slot);
	const bool bHasPower = ItemAttackStats::HasRequiredPower(*Values);
	Out.bHeats = !Resource.IsValid() && DescribeHeat(Slot, Out);
	Out.bUnable = !bHasPower || !bHasResource;
	if (Out.bUnable)
	{
		Out.Status = bHasPower ? Settings.NoResourceText : Settings.NoPowerText;
	}
	else if (bShowReady)
	{
		Out.Status = Settings.ReadyText;
	}
	return Out.bHeats || Out.bUnable || Resource.IsValid();
}

bool USlotHeatStatusComponent::DescribeHeat(const int32 Slot, FHudSlotHeat& Out) const
{
	const float Limit = Heat->GetLimit(Slot);
	if (Limit <= 0.f)
	{
		return false;
	}
	Out.Fraction = Heat->GetHeat(Slot) / Limit;
	Out.CoolingRate = Heat->GetCooling(Slot) / Limit;
	Out.bJammed = Heat->IsJammed(Slot);
	if (Out.bJammed && SlotHeatStatusLocal::HasCoolingButton(*Builds, Slot) && !Heat->HasOverheated(Slot))
	{
		const FSlotOverheat& Rules = GetDefault<UItemBuildSettings>()->Overheat;
		Out.WindowFrom = Rules.From;
		Out.WindowTo = Rules.To;
	}
	return true;
}
