#include "Blood/BleedingComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Blood/BloodPuddleSubsystem.h"
#include "Blood/BloodRules.h"
#include "Blood/BloodSettings.h"
#include "Engine/World.h"
#include "Shooting/HealthAttributeSet.h"
#include "Shooting/ShootingTags.h"
#include "TypicalShooter.h"

UBleedingComponent::UBleedingComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UBleedingComponent::BeginPlay()
{
	Super::BeginPlay();
	if (!GetOwner()->HasAuthority())
	{
		return;
	}
	const UAbilitySystemComponent* Asc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
	const UHealthAttributeSet* Health = Asc ? Asc->GetSet<UHealthAttributeSet>() : nullptr;
	if (!Health)
	{
		UE_LOG(LogTypicalShooter, Warning, TEXT("%s: bleeding needs an ASC with a health attribute set"), *GetNameSafe(GetOwner()));
		return;
	}
	Health->GetHurtDelegate().AddUObject(this, &UBleedingComponent::HandleHurt);
}

void UBleedingComponent::HandleHurt(const float LostHealth, const FGameplayTagContainer& Tags)
{
	const UBloodRules* Rules = UBloodSettings::GetRules();
	if (!Rules || Rules->Prices.Wound <= 0.f || Tags.HasTag(ShootingTags::Damage_Trait_Burning))
	{
		return;
	}
	Pending += LostHealth / Rules->Prices.Wound;
	UBloodPuddleSubsystem* Floor = GetWorld()->GetSubsystem<UBloodPuddleSubsystem>();
	if (Floor && Pending >= Rules->SmallestSpill && Floor->Spill(GetOwner()->GetActorLocation(), Pending))
	{
		Pending = 0.f;
	}
}
