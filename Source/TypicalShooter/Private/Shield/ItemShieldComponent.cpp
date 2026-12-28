#include "Shield/ItemShieldComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "InventoryComponent.h"
#include "ItemAbilities/ItemCurse.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/ItemBuildComponent.h"
#include "ItemBuild/ItemBuildTags.h"
#include "ItemBuild/SlotHeatComponent.h"
#include "Shield/ShieldTypes.h"
#include "Stats/CharacterStatsAttributeSet.h"

UItemShieldComponent::UItemShieldComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UItemShieldComponent::OnRegister()
{
	Super::OnRegister();
	Builds = GetOwner() ? GetOwner()->FindComponentByClass<UItemBuildComponent>() : nullptr;
	if (Builds.IsValid())
	{
		BuildsChangedHandle = Builds->GetBuildsChangedDelegate().AddUObject(this, &ThisClass::HandleBuildsChanged);
		UpdateArmor();
	}
}

void UItemShieldComponent::OnUnregister()
{
	if (Builds.IsValid())
	{
		Builds->GetBuildsChangedDelegate().Remove(BuildsChangedHandle);
	}
	Super::OnUnregister();
}

void UItemShieldComponent::BeginPlay()
{
	Super::BeginPlay();
	UpdateArmor(); // the owner's attributes may have come after the builds
}

FShotDamage UItemShieldComponent::Absorb(const FShotDamage& Damage)
{
	AActor* Owner = GetOwner();
	USlotHeatComponent* Heat = Owner ? Owner->FindComponentByClass<USlotHeatComponent>() : nullptr;
	const int32 Slot = FindSlot();
	const FItemBuildValues* Values = GetValues(Slot);
	const float Room = Heat && Values ? Heat->GetRoom(Slot) : 0.f;
	FShotDamage Passed = Damage;
	float Left = Room;
	FBlockShieldBehavior().Absorb(Passed, Left);
	if (Left >= Room)
	{
		return Passed;
	}
	// Used up, it overheats for certain, whatever the rounding.
	Heat->AddHeat(Slot, Left > 0.f ? Room - Left : Values->Get(ItemBuildTags::Item_Property_MaxHeat));
	const FItemCurse* Given = Values->FindReplacement<FItemCurse>();
	if (const FReceiverCurse* Curse = Given ? Given->Curse.GetPtr<FReceiverCurse>() : nullptr)
	{
		Curse->OnShieldBlock(*Owner);
	}
	return Passed;
}

void UItemShieldComponent::UpdateArmor() const
{
	const AActor* Owner = GetOwner();
	UAbilitySystemComponent* Asc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Owner);
	const FGameplayAttribute Armor = UCharacterStatsAttributeSet::GetAttribute(ECharacterStat::Armor);
	if (Asc && Owner->HasAuthority() && Asc->HasAttributeSetForAttribute(Armor))
	{
		const FItemBuildValues* Values = GetValues(FindSlot());
		Asc->SetNumericAttributeBase(Armor, Values ? Values->Get(ItemBuildTags::Item_Property_Armor) : 0.f);
	}
}

int32 UItemShieldComponent::FindSlot() const
{
	const UInventoryComponent* Inventory = Builds.IsValid() ? Builds->GetInventory() : nullptr;
	const UInventorySlotLayout* Layout = Inventory ? Inventory->GetSlotLayout() : nullptr;
	return Layout ? Layout->Slots.IndexOfByPredicate([](const FInventorySlot& Slot) { return Slot.Role == ItemBuildTags::Item_Role_Shield; }) : INDEX_NONE;
}

const FItemBuildValues* UItemShieldComponent::GetValues(const int32 Slot) const
{
	const FItemSlotBuild* Build = Builds.IsValid() ? Builds->GetSlotBuild(Slot) : nullptr;
	return Build ? Build->GetValues() : nullptr;
}
