#include "GameLoop/ItemRebirthAbility.h"

#include "Engine/World.h"
#include "ItemAbilities/ItemTrigger.h"
#include "ItemBuild/ItemBuildTags.h"
#include "Math/UnitConversion.h"
#include "Shooting/HealthComponent.h"
#include "TimerManager.h"
#include "TypicalShooter.h"

namespace ItemRebirthLocal
{
	UHealthComponent* FindHealth(const AActor* Avatar)
	{
		return Avatar ? Avatar->FindComponentByClass<UHealthComponent>() : nullptr;
	}
}

void UItemRebirthAbility::OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	Super::OnGiveAbility(ActorInfo, Spec);
	UHealthComponent* Health = ItemRebirthLocal::FindHealth(GetAvatarActorFromActorInfo());
	if (Health && ActorInfo->IsNetAuthority())
	{
		Health->GetRescueDelegate().BindUObject(this, &ThisClass::TryRebirth);
	}
}

void UItemRebirthAbility::OnRemovedFromSlot_Implementation()
{
	Super::OnRemovedFromSlot_Implementation();
	UHealthComponent* Health = ItemRebirthLocal::FindHealth(GetAvatarActorFromActorInfo());
	if (Health && Health->GetRescueDelegate().IsBoundToObject(this))
	{
		Health->GetRescueDelegate().Unbind();
	}
}

bool UItemRebirthAbility::IsReady() const
{
	const bool bCanPay = Resource.IsValid() ? FindResource(Resource) != nullptr
		: GetItemProperty(ItemBuildTags::Item_Property_MaxHeat) > 0.f && !IsJammed();
	return bCanPay && GetRebirthHealth() > 0.f;
}

float UItemRebirthAbility::TryRebirth()
{
	if (!IsReady())
	{
		return 0.f;
	}
	const float Health = GetRebirthHealth();
	const bool bPaid = Resource.IsValid() ? AbsorbItem(Resource) != nullptr : AddHeat(GetItemProperty(ItemBuildTags::Item_Property_MaxHeat));
	if (!bPaid)
	{
		return 0.f;
	}
	UE_LOG(LogTypicalShooter, Log, TEXT("%s is reborn with %.0f health"), *GetNameSafe(GetAvatarActorFromActorInfo()), Health);
	// The hit is not over: what the item does about it must not get into the middle of it.
	GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this, Health]
	{
		Tell(MakeTrigger(ItemTriggerTags::Item_Trigger_Reborn, Health));
	}));
	return Health;
}

float UItemRebirthAbility::GetRebirthHealth() const
{
	const UHealthComponent* Health = ItemRebirthLocal::FindHealth(GetAvatarActorFromActorInfo());
	const float Percent = GetItemProperty(ItemBuildTags::Item_Property_RebirthHealth);
	return Health ? Health->GetMaxHealth() * FUnitConversion::Convert(Percent, EUnit::Percentage, EUnit::Multiplier) : 0.f;
}
