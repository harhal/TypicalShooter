#include "Enemies/EnemyPhasesComponent.h"

#include "Enemies/EnemyTankComponent.h"
#include "GameFramework/Actor.h"
#include "Misc/DataValidation.h"
#include "Net/UnrealNetwork.h"
#include "Shooting/GasDamageReceiverComponent.h"
#include "Shooting/HealthComponent.h"

int32 EnemyPhases::Choose(const TConstArrayView<FEnemyPhase> Later, const float HealthShare, const int32 Current)
{
	const int32 Reached = Later.FindLastByPredicate([HealthShare](const FEnemyPhase& Phase) { return HealthShare <= Phase.HealthShare; }) + 1;
	return FMath::Max(Current, Reached);
}

UEnemyPhasesComponent::UEnemyPhasesComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UEnemyPhasesComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UEnemyPhasesComponent, Phase);
}

const FEnemyPhase& UEnemyPhasesComponent::Of(const AActor* Enemy)
{
	static const FEnemyPhase First;
	const UEnemyPhasesComponent* Phases = Enemy ? Enemy->FindComponentByClass<UEnemyPhasesComponent>() : nullptr;
	return Phases && Phases->Later.IsValidIndex(Phases->Phase - 1) ? Phases->Later[Phases->Phase - 1] : First;
}

void UEnemyPhasesComponent::BeginPlay()
{
	Super::BeginPlay();
	if (GetOwner()->HasAuthority())
	{
		if (UHealthComponent* Health = GetOwner()->FindComponentByClass<UHealthComponent>())
		{
			Health->GetHudHealthChangedDelegate().AddUObject(this, &UEnemyPhasesComponent::HandleHealthChanged);
		}
		if (UGasDamageReceiverComponent* Receiver = GetOwner()->FindComponentByClass<UGasDamageReceiverComponent>())
		{
			Receiver->GetDamageScale().BindUObject(this, &UEnemyPhasesComponent::ScaleDamage);
		}
	}
	if (Phase > 0)
	{
		ChangedDelegate.Broadcast(Phase, true);
	}
}

void UEnemyPhasesComponent::HandleHealthChanged()
{
	const UHealthComponent* Health = GetOwner()->FindComponentByClass<UHealthComponent>();
	// The dead go nowhere: no armour falls off a boss that is falling itself.
	if (Health->GetHealth() <= 0.f || Health->GetMaxHealth() <= 0.f)
	{
		return;
	}
	const int32 Now = EnemyPhases::Choose(Later, Health->GetHealth() / Health->GetMaxHealth(), Phase);
	if (Now != Phase)
	{
		Phase = Now;
		OnRep_Phase();
	}
}

void UEnemyPhasesComponent::OnRep_Phase()
{
	// Before BeginPlay: that tells it.
	if (HasBegunPlay())
	{
		ChangedDelegate.Broadcast(Phase, false);
	}
}

float UEnemyPhasesComponent::ScaleDamage(const FHitResult& Hit) const
{
	return Cast<UEnemyTankComponent>(Hit.GetComponent()) ? 1.f : Of(GetOwner()).BodyDamageScale;
}

#if WITH_EDITOR
EDataValidationResult UEnemyPhasesComponent::IsDataValid(FDataValidationContext& Context) const
{
	float Before = 1.f;
	for (const FEnemyPhase& Next : Later)
	{
		if (Next.HealthShare <= 0.f || Next.HealthShare >= Before)
		{
			Context.AddError(INVTEXT("A phase never begins or not after the one before it: Later -> Health Share."));
		}
		Before = Next.HealthShare;
		if (FMath::Min(Next.StunScale, FMath::Min3(Next.PauseScale, Next.BodyDamageScale, Next.TankHealthScale)) <= 0.f)
		{
			Context.AddError(INVTEXT("A phase leaves no pause, stun, damage or tank: Later, the scales."));
		}
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
