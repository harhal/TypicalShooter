#include "UI/CombatHud/SlotHeatStatusComponent.h"

#include "GameFramework/Actor.h"
#include "ItemBuild/ItemBuildComponent.h"
#include "ItemBuild/ItemBuildSettings.h"
#include "ItemBuild/ItemBuildTags.h"
#include "ItemBuild/SlotHeatComponent.h"
#include "UI/CombatHud/CombatHudSettings.h"
#include "Weapons/ActiveWeaponComponent.h"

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
		if (Describe(WeaponSlots[Position], Weapon))
		{
			Weapon.Name = FText::Format(Settings.WeaponHeatFormat, Position + 1); // the number of its key
			Weapon.bActive = WeaponSlots[Position] == Weapons->GetActiveSlot();
			Result.Add(MoveTemp(Weapon));
		}
	}
	FHudSlotHeat Shield;
	if (Describe(Builds->FindSlot(ItemBuildTags::Item_Role_Shield), Shield))
	{
		Shield.Name = Settings.ShieldHeatText;
		Result.Add(MoveTemp(Shield));
	}
	return Result;
}

bool USlotHeatStatusComponent::Describe(const int32 Slot, FHudSlotHeat& Out) const
{
	const float Limit = Heat->GetLimit(Slot);
	if (Limit <= 0.f)
	{
		return false;
	}
	Out.Fraction = Heat->GetHeat(Slot) / Limit;
	Out.CoolingRate = Heat->GetCooling(Slot) / Limit;
	Out.bJammed = Heat->IsJammed(Slot);
	if (Out.bJammed && !Heat->HasOverheated(Slot))
	{
		const FSlotOverheat& Rules = GetDefault<UItemBuildSettings>()->Overheat;
		Out.WindowFrom = Rules.From;
		Out.WindowTo = Rules.To;
	}
	return true;
}
