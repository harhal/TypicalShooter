#include "Enemies/EnemyTankComponent.h"

#include "Components/SphereComponent.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyDeathComponent.h"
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
	if (GetOwner()->HasAuthority())
	{
		Battery.Fill();
	}
}

void UEnemyTankComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UEnemyTankComponent, Battery);
	DOREPLIFETIME(UEnemyTankComponent, FallShift);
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
	if (HasExploded())
	{
		ShowExploded(true);
	}
}

void UEnemyTankComponent::HandleDamage(const FShotDamage& Damage, const FHitResult& Hit)
{
	const AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(GetOwner());
	// A blast hits no component: the cores are shielded from it.
	if (!Battery.HasCores() || Hit.GetComponent() != this || !Enemy || Enemy->IsInvulnerable())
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
	Battery.Spend();
	ApplyCores();
	ShowExploded(false);
	AEnemyCharacter* Enemy = CastChecked<AEnemyCharacter>(GetOwner());
	Battery.Blast.Explode(*Enemy, GetComponentLocation(), GetDamageScale(), Enemy);
	Enemy->GetHealth()->Lose(OwnerLossShare * Enemy->GetHealth()->GetMaxHealth());
}

UEnemyTankComponent* UEnemyTankComponent::FindForUser(const AEnemyCharacter& Enemy, const AActor& User)
{
	UEnemyTankComponent* Nearest = nullptr;
	const auto DistanceTo = [&User](const UEnemyTankComponent* Tank) { return FVector::DistSquared(Tank->GetComponentLocation(), User.GetActorLocation()); };
	for (UEnemyTankComponent* Tank : TInlineComponentArray<UEnemyTankComponent*>(&Enemy))
	{
		if (Enemy.IsDead() && !Tank->HasExploded() && (!Nearest || DistanceTo(Tank) < DistanceTo(Nearest)))
		{
			Nearest = Tank;
		}
	}
	return Nearest;
}

ANeoPlasmaCore* UEnemyTankComponent::TakeCore()
{
	ANeoPlasmaCore* Core = GetOwner()->HasAuthority() ? Battery.TakeOut(*GetWorld(), GetComponentLocation(), GetDamageScale()) : nullptr;
	if (Core)
	{
		Changed();
	}
	return Core;
}

void UEnemyTankComponent::PutCore(AActor& Core)
{
	if (GetOwner()->HasAuthority() && Battery.Accepts(Core))
	{
		Battery.PutIn(Core);
		Changed();
	}
}

void UEnemyTankComponent::Changed()
{
	ApplyCores();
	GetOwner()->ForceNetUpdate();
}

void UEnemyTankComponent::HandleOwnerDied()
{
	if (GetOwner()->HasAuthority())
	{
		FallShift = CastChecked<AEnemyCharacter>(GetOwner())->GetDeath()->FindShift(LiesAt, TakeRadius);
	}
	if (HasExploded())
	{
		Super::HandleOwnerDied();
		return;
	}
	ApplyCollision();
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

void UEnemyTankComponent::SlideAside(const float Share)
{
	const USceneComponent* Body = GetAttachParent();
	const FVector Way = Share * (FallShift - CastChecked<AEnemyCharacter>(GetOwner())->GetDeath()->GetFallShift());
	const FVector Aside = Body->GetSocketTransform(GetAttachSocketName()).InverseTransformVector(Way);
	for (USceneComponent* Part : Body->GetAttachChildren())
	{
		if (Part && Part->GetAttachSocketName() == GetAttachSocketName())
		{
			Part->SetRelativeLocation(CastChecked<USceneComponent>(Part->GetArchetype())->GetRelativeLocation() + Aside);
		}
	}
}

void UEnemyTankComponent::ApplyCollision()
{
	const ECollisionEnabled::Type Whole = CastChecked<UPrimitiveComponent>(GetArchetype())->GetCollisionEnabled();
	SetCollisionEnabled(Battery.HasCores() ? Whole : ECollisionEnabled::NoCollision);
}

void UEnemyTankComponent::ApplyCores()
{
	ApplyCollision();
	OnCoresChanged.Broadcast(GetCoresLeft());
}

void UEnemyTankComponent::ShowExploded(const bool bInstant)
{
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (Reach)
	{
		Reach->DestroyComponent();
		Reach = nullptr;
	}
	SetVisibility(false, true);
	OnExploded.Broadcast(bInstant);
}

void UEnemyTankComponent::OnRep_Battery()
{
	ApplyCores();
	// Before BeginPlay: that shows it.
	if (HasExploded() && HasBegunPlay())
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
	Battery.Validate(Context);
	if (Battery.Cores <= 0 || TakeRadius <= 0.f)
	{
		Context.AddError(INVTEXT("The tank is empty or nobody reaches what is in it: Battery -> Cores, Take Radius."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
