#include "Shield/ItemShieldAbility.h"

#include "AbilitySystemComponent.h"
#include "ItemAbilities/ItemCurse.h"
#include "ItemAbilities/ItemTrigger.h"
#include "ItemBuild/ItemBuildSolver.h"
#include "ItemBuild/ItemBuildTags.h"
#include "ItemBuild/SlotHeatComponent.h"
#include "Shield/ShieldTypes.h"
#include "Stats/CharacterStatsAttributeSet.h"

UItemShieldAbility* UItemShieldAbility::FindOn(const UAbilitySystemComponent& Owner)
{
	for (const FGameplayAbilitySpec& Spec : Owner.GetActivatableAbilities())
	{
		if (UItemShieldAbility* Shield = Cast<UItemShieldAbility>(Spec.GetPrimaryInstance()))
		{
			return Shield;
		}
	}
	return nullptr;
}

FShotDamage UItemShieldAbility::Absorb(const FShotDamage& Damage)
{
	AActor* Owner = GetAvatarActorFromActorInfo();
	const USlotHeatComponent* Heat = Owner ? Owner->FindComponentByClass<USlotHeatComponent>() : nullptr;
	const FItemBuildValues* Values = GetBuildValues();
	const float Room = Heat && Values ? Heat->GetRoom(GetItemSlot()) : 0.f;
	FShotDamage Passed = Damage;
	float Left = Room;
	FBlockShieldBehavior().Absorb(Passed, Left);
	if (Left >= Room)
	{
		return Passed;
	}
	// Used up, it jams for certain, whatever the rounding.
	AddHeat(Left > 0.f ? Room - Left : GetItemProperty(ItemBuildTags::Item_Property_MaxHeat));
	const FItemCurse* Given = Values->FindReplacement<FItemCurse>();
	if (const FReceiverCurse* Curse = Given ? Given->Curse.GetPtr<FReceiverCurse>() : nullptr)
	{
		Curse->OnShieldBlock(*Owner);
	}
	TellBlock(Damage, Room - Left);
	return Passed;
}

void UItemShieldAbility::OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	Super::OnGiveAbility(ActorInfo, Spec);
	const AActor* Owner = GetAvatarActorFromActorInfo();
	if (USlotHeatComponent* Heat = Owner && Owner->HasAuthority() ? Owner->FindComponentByClass<USlotHeatComponent>() : nullptr)
	{
		JamHandle = Heat->GetJamDelegate().AddUObject(this, &ThisClass::HandleJam);
	}
	SetArmor(GetItemProperty(ItemBuildTags::Item_Property_Armor));
}

void UItemShieldAbility::OnBuildChanged_Implementation()
{
	Super::OnBuildChanged_Implementation();
	SetArmor(GetItemProperty(ItemBuildTags::Item_Property_Armor));
}

void UItemShieldAbility::OnRemovedFromSlot_Implementation()
{
	Super::OnRemovedFromSlot_Implementation();
	const AActor* Owner = GetAvatarActorFromActorInfo();
	if (USlotHeatComponent* Heat = Owner ? Owner->FindComponentByClass<USlotHeatComponent>() : nullptr)
	{
		Heat->GetJamDelegate().Remove(JamHandle);
	}
	SetArmor(0.f);
}

void UItemShieldAbility::TellBlock(const FShotDamage& Damage, const float Stopped)
{
	FItemTrigger Trigger = MakeTrigger(ItemTriggerTags::Item_Trigger_Shield_Block, Stopped);
	if (AActor* Shooter = Damage.Instigator.Get())
	{
		Trigger.Target = Shooter;
		Trigger.Direction = (Shooter->GetActorLocation() - Trigger.Location).GetSafeNormal();
	}
	Tell(Trigger);
}

void UItemShieldAbility::HandleJam(const int32 Slot, const bool bJammed)
{
	if (Slot == GetItemSlot())
	{
		Tell(MakeTrigger(bJammed ? ItemTriggerTags::Item_Trigger_Heat_Jammed : ItemTriggerTags::Item_Trigger_Heat_Cold));
	}
}

void UItemShieldAbility::SetArmor(const float Armor) const
{
	UAbilitySystemComponent* Asc = GetAbilitySystemComponentFromActorInfo();
	const FGameplayAttribute Attribute = UCharacterStatsAttributeSet::GetAttribute(ECharacterStat::Armor);
	if (Asc && Asc->IsOwnerActorAuthoritative() && Asc->HasAttributeSetForAttribute(Attribute))
	{
		Asc->SetNumericAttributeBase(Attribute, Armor);
	}
}
