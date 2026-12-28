#include "Enemies/EnemyTankComponent.h"

#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyLevelSettings.h"
#include "Enemies/EnemyPhasesComponent.h"
#include "Enemies/Types/EnemyExplosion.h"
#include "Misc/DataValidation.h"
#include "Net/UnrealNetwork.h"
#include "Shooting/GasDamageReceiverComponent.h"
#include "Shooting/HealthComponent.h"

void UEnemyTankComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UEnemyTankComponent, bExploded);
}

float UEnemyTankComponent::GetHealthLeft() const
{
	const AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(GetOwner());
	return Enemy ? FMath::Max(0.f, HealthShare * Enemy->GetHealth()->GetMaxHealth() - DamageTaken) * UEnemyPhasesComponent::Of(Enemy).TankHealthScale : 0.f;
}

void UEnemyTankComponent::BeginPlay()
{
	Super::BeginPlay();
	UGasDamageReceiverComponent* Receiver = GetOwner()->FindComponentByClass<UGasDamageReceiverComponent>();
	if (Receiver && GetOwner()->HasAuthority())
	{
		Receiver->GetDamageReceivedDelegate().AddUObject(this, &UEnemyTankComponent::HandleDamage);
	}
	if (bExploded)
	{
		ShowExploded(true);
	}
}

void UEnemyTankComponent::HandleDamage(const FShotDamage& Damage, const FHitResult& Hit)
{
	const AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(GetOwner());
	if (bExploded || Hit.GetComponent() != this || !Enemy || Enemy->IsInvulnerable())
	{
		return;
	}
	// A phase shrinks what is left of the tank, so that a damaged one does not blow up by itself: a hit takes more of it.
	DamageTaken += Damage.GetTotal() / UEnemyPhasesComponent::Of(Enemy).TankHealthScale;
	DamagedDelegate.Broadcast(Damage.GetTotal());
	if (GetHealthLeft() <= 0.f)
	{
		Explode();
	}
}

void UEnemyTankComponent::Explode()
{
	bExploded = true;
	ShowExploded(false);
	AEnemyCharacter* Enemy = CastChecked<AEnemyCharacter>(GetOwner());
	const float Damage = BlastDamage * GetDefault<UEnemyLevelSettings>()->GetDamageMultiplier(Enemy->GetEnemyLevel());
	EnemyExplosion::Explode(*GetWorld(), GetComponentLocation(), BlastRadius, Damage, Enemy, BlastEdgeShare);
	Enemy->GetHealth()->Lose(OwnerLossShare * Enemy->GetHealth()->GetMaxHealth());
}

void UEnemyTankComponent::ShowExploded(const bool bInstant)
{
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetVisibility(false, true);
	OnExploded.Broadcast(bInstant);
}

void UEnemyTankComponent::OnRep_Exploded()
{
	// Before BeginPlay: that shows it.
	if (HasBegunPlay())
	{
		ShowExploded(false);
	}
}

#if WITH_EDITOR
EDataValidationResult UEnemyTankComponent::IsDataValid(FDataValidationContext& Context) const
{
	if (HealthShare <= 0.f || OwnerLossShare <= 0.f)
	{
		Context.AddError(INVTEXT("The tank has no health or its explosion takes none: Health Share, Owner Loss Share."));
	}
	if (BlastRadius <= 0.f || BlastDamage <= 0.f)
	{
		Context.AddError(INVTEXT("The tank explodes without a blast: Blast Radius, Blast Damage."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
