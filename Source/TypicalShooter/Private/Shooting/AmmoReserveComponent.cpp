#include "Shooting/AmmoReserveComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Shooting/AmmoAttributeSet.h"
#include "Shooting/AmmoDisplay.h"
#include "Shooting/ShootingTags.h"

UAmmoReserveComponent::UAmmoReserveComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

TArray<FHudAmmoReserve> UAmmoReserveComponent::GetHudAmmoReserves() const
{
	const UAbilitySystemComponent* AscPtr = Asc.Get();
	return AscPtr ? AmmoDisplay::GetReserves(*AscPtr) : TArray<FHudAmmoReserve>();
}

void UAmmoReserveComponent::BeginPlay()
{
	Super::BeginPlay();
	UAbilitySystemComponent* AscPtr = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
	Asc = AscPtr;
	if (!AscPtr)
	{
		return;
	}
	for (const FGameplayTag& AmmoType : ShootingTags::GetAmmoTypes())
	{
		const FGameplayAttribute Reserve = UAmmoAttributeSet::GetReserveAttribute(AmmoType);
		if (Reserve.IsValid())
		{
			AscPtr->GetGameplayAttributeValueChangeDelegate(Reserve).AddUObject(this, &UAmmoReserveComponent::HandleReserveChanged);
		}
	}
}

void UAmmoReserveComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UAbilitySystemComponent* AscPtr = Asc.Get())
	{
		for (const FGameplayTag& AmmoType : ShootingTags::GetAmmoTypes())
		{
			const FGameplayAttribute Reserve = UAmmoAttributeSet::GetReserveAttribute(AmmoType);
			if (Reserve.IsValid())
			{
				AscPtr->GetGameplayAttributeValueChangeDelegate(Reserve).RemoveAll(this);
			}
		}
	}
	Super::EndPlay(EndPlayReason);
}

void UAmmoReserveComponent::HandleReserveChanged(const FOnAttributeChangeData& Data)
{
	ChangedDelegate.Broadcast();
}
