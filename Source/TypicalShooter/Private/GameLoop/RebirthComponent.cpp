#include "GameLoop/RebirthComponent.h"

#include "GameLoop/RunSession.h"
#include "ItemBuild/ItemBuildComponent.h"
#include "ItemBuild/ItemBuildTags.h"
#include "Math/UnitConversion.h"
#include "Shooting/HealthComponent.h"
#include "TypicalShooter.h"

URebirthComponent::URebirthComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void URebirthComponent::BeginPlay()
{
	Super::BeginPlay();
	UHealthComponent* Health = GetOwner()->FindComponentByClass<UHealthComponent>();
	if (!Health || !GetOwner()->HasAuthority())
	{
		return;
	}
	Health->GetRescueDelegate().BindUObject(this, &ThisClass::TryRebirth);
	if (URunSession* Session = URunSession::Get(this))
	{
		Session->GetLevelBegunDelegate().AddUObject(this, &ThisClass::Restore);
	}
}

float URebirthComponent::TryRebirth()
{
	const float Health = bUsed ? 0.f : GetRebirthHealth();
	if (Health > 0.f)
	{
		bUsed = true;
		UE_LOG(LogTypicalShooter, Log, TEXT("%s is reborn with %.0f health"), *GetNameSafe(GetOwner()), Health);
	}
	return Health;
}

float URebirthComponent::GetRebirthHealth() const
{
	const UItemBuildComponent* Builds = GetOwner()->FindComponentByClass<UItemBuildComponent>();
	const FItemSlotBuild* Build = Builds ? Builds->GetSlotBuild(Builds->FindSlot(ItemBuildTags::Item_Role_Rebirth)) : nullptr;
	const FItemBuildValues* Values = Build ? Build->GetValues() : nullptr;
	const UHealthComponent* Health = GetOwner()->FindComponentByClass<UHealthComponent>();
	const float Percent = Values ? Values->Get(ItemBuildTags::Item_Property_RebirthHealth) : 0.f;
	return Health ? Health->GetMaxHealth() * FUnitConversion::Convert(Percent, EUnit::Percentage, EUnit::Multiplier) : 0.f;
}
