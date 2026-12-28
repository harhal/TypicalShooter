#include "Weapons/WeaponAbilityComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "InventoryItem.h"
#include "ItemBuild/ItemBuildComponent.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "Shooting/AttackTypes.h"
#include "Weapons/ActiveWeaponComponent.h"

UWeaponAbilityComponent::UWeaponAbilityComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UWeaponAbilityComponent::OnRegister()
{
	Super::OnRegister();
	const AActor* Owner = GetOwner();
	Builds = Owner ? Owner->FindComponentByClass<UItemBuildComponent>() : nullptr;
	Weapons = Owner ? Owner->FindComponentByClass<UActiveWeaponComponent>() : nullptr;
	if (Builds.IsValid() && Weapons.IsValid())
	{
		BuildsChangedHandle = Builds->GetBuildsChangedDelegate().AddUObject(this, &ThisClass::HandleBuildsChanged);
		WeaponChangedHandle = Weapons->GetChangedDelegate().AddUObject(this, &ThisClass::Sync);
		Sync();
	}
}

void UWeaponAbilityComponent::OnUnregister()
{
	if (Builds.IsValid())
	{
		Builds->GetBuildsChangedDelegate().Remove(BuildsChangedHandle);
	}
	if (Weapons.IsValid())
	{
		Weapons->GetChangedDelegate().Remove(WeaponChangedHandle);
	}
	Super::OnUnregister();
}

UInventoryItem* UWeaponAbilityComponent::FindWeapon() const
{
	const FItemSlotBuild* Build = Builds.IsValid() && Weapons.IsValid() ? Builds->GetSlotBuild(Weapons->GetActiveSlot()) : nullptr;
	return Build ? Build->GetBase() : nullptr;
}

void UWeaponAbilityComponent::Sync()
{
	const AActor* Owner = GetOwner();
	UAbilitySystemComponent* Asc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Owner);
	UInventoryItem* Current = FindWeapon();
	if (!Asc || !Owner->HasAuthority() || Weapon.Get() == Current)
	{
		return;
	}
	if (Granted.IsValid())
	{
		Asc->ClearAbility(Granted);
		Granted = FGameplayAbilitySpecHandle();
	}
	Weapon = Current;
	const FInventoryItemManifest* Manifest = Current ? Current->GetItemManifest() : nullptr;
	const FItemBuild_ItemFragment* Fragment = Manifest ? Manifest->GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
	if (Fragment && Fragment->Ability)
	{
		Granted = Asc->GiveAbility(FGameplayAbilitySpec(Fragment->Ability, 1, static_cast<int32>(EAttackInputID::PrimaryAttack), Current));
	}
}
