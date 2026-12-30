#include "Enemies/EnemyTankComponent.h"

#include "Components/SphereComponent.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyLevelSettings.h"
#include "Enemies/EnemyPhasesComponent.h"
#include "Misc/DataValidation.h"
#include "NeoPlasma/NeoPlasmaCore.h"
#include "Net/UnrealNetwork.h"
#include "Shooting/GasDamageReceiverComponent.h"
#include "Shooting/HealthComponent.h"

UEnemyTankComponent::UEnemyTankComponent()
{
	bWantsInitializeComponent = true;
}

void UEnemyTankComponent::InitializeComponent()
{
	Super::InitializeComponent();
	// On a client it stays 0 until told: an emptied tank is not sent to who joins later.
	CoresLeft = GetOwner()->HasAuthority() ? Cores : 0;
}

void UEnemyTankComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UEnemyTankComponent, bExploded);
	DOREPLIFETIME(UEnemyTankComponent, CoresLeft);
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
	// A blast hits no component: the cores are shielded from it.
	if (bExploded || CoresLeft <= 0 || Hit.GetComponent() != this || !Enemy || Enemy->IsInvulnerable())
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

float UEnemyTankComponent::GetDamageScale() const
{
	return GetDefault<UEnemyLevelSettings>()->GetDamageMultiplier(CastChecked<AEnemyCharacter>(GetOwner())->GetEnemyLevel());
}

void UEnemyTankComponent::Explode()
{
	bExploded = true;
	CoresLeft = 0;
	ApplyCores();
	ShowExploded(false);
	AEnemyCharacter* Enemy = CastChecked<AEnemyCharacter>(GetOwner());
	Blast.Explode(*Enemy, GetComponentLocation(), GetDamageScale(), Enemy);
	Enemy->GetHealth()->Lose(OwnerLossShare * Enemy->GetHealth()->GetMaxHealth());
}

UEnemyTankComponent* UEnemyTankComponent::FindToTakeFrom(const AEnemyCharacter& Enemy, const FVector& Taker)
{
	UEnemyTankComponent* Nearest = nullptr;
	for (UEnemyTankComponent* Tank : TInlineComponentArray<UEnemyTankComponent*>(&Enemy))
	{
		const bool bGives = Enemy.IsDead() && Tank->CoresLeft > 0;
		if (bGives && (!Nearest || FVector::DistSquared(Tank->GetComponentLocation(), Taker) < FVector::DistSquared(Nearest->GetComponentLocation(), Taker)))
		{
			Nearest = Tank;
		}
	}
	return Nearest;
}

ANeoPlasmaCore* UEnemyTankComponent::TakeCore()
{
	if (CoresLeft <= 0 || !GetOwner()->HasAuthority())
	{
		return nullptr;
	}
	--CoresLeft;
	ApplyCores();
	GetOwner()->ForceNetUpdate();
	return ANeoPlasmaCore::Drop(*GetWorld(), CoreClass, FTransform(GetComponentLocation()), FVector::ZeroVector, GetDamageScale());
}

void UEnemyTankComponent::HandleOwnerDied()
{
	if (CoresLeft <= 0)
	{
		Super::HandleOwnerDied();
		return;
	}
	if (!Reach)
	{
		Reach = NewObject<USphereComponent>(this);
		Reach->InitSphereRadius(TakeRadius);
		Reach->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Reach->SetCollisionResponseToAllChannels(ECR_Ignore);
		Reach->SetCollisionResponseToChannel(ECC_GameTraceChannel2, ECR_Overlap);
		Reach->SetupAttachment(this);
		Reach->RegisterComponent();
	}
}

void UEnemyTankComponent::ApplyCores()
{
	if (CoresLeft <= 0)
	{
		SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (Reach)
		{
			Reach->DestroyComponent();
			Reach = nullptr;
		}
	}
	OnCoresChanged.Broadcast(CoresLeft);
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
	if (!Blast.IsComplete())
	{
		Context.AddError(INVTEXT("The tank explodes without a blast or a pool: Blast."));
	}
	if (!CoreClass || Cores <= 0 || TakeRadius <= 0.f)
	{
		Context.AddError(INVTEXT("The tank is empty or nobody reaches what is in it: Core Class, Cores, Take Radius."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
