#include "Enemies/Types/EnemyImpDrone.h"

#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/EnemyLevelSettings.h"
#include "Enemies/Types/EnemyLookComponent.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/DataValidation.h"
#include "NeoPlasma/NeoPlasmaCore.h"
#include "Net/UnrealNetwork.h"
#include "Shooting/AttackGameplayAbility.h"
#include "Shooting/HealthComponent.h"
#include "TypicalShooter.h"

AEnemyImpDrone::AEnemyImpDrone()
{
	Telegraph = CreateDefaultSubobject<UEnemyTelegraphComponent>(TEXT("Telegraph"));

	// No head: the zone is its tank, in the middle of the body (R25: a hit detonates it).
	GetHeadWeakSpot()->Kind = EEnemyWeakSpotKind::Core;

	AllowedRoles = {EEnemyRole::Pressure, EEnemyRole::Flank};
	bCanRetreat = false;
	CoverUse = FEnemyCoverUseByRole();
	CoverUse.Pressure = EEnemyCoverUse::Never;
	CoverUse.Flank = EEnemyCoverUse::Never;
	CoverUse.Cover = EEnemyCoverUse::Never;
}

void AEnemyImpDrone::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AEnemyImpDrone, Mode);
	DOREPLIFETIME(AEnemyImpDrone, bCoreGone);
}

void AEnemyImpDrone::TakeOff(const AActor* Target)
{
	AttackTarget = Target;
	SetMode(EImpDroneMode::Active);
	GetAbilitySystemComponent()->AddLooseGameplayTag(EnemyTags::State_Flying);
	// No navigation in the air, it steers itself (Fly).
	if (AController* OwnController = GetController())
	{
		OwnController->StopMovement();
	}
	GetCharacterMovement()->SetMovementMode(MOVE_Flying);
	GetCharacterMovement()->MaxFlySpeed = Flight.Speed;
	TakeOffTime = GetWorld()->GetTimeSeconds();
	FlightPhase = FMath::FRandRange(0.f, UE_TWO_PI);
}

void AEnemyImpDrone::SetMode(const EImpDroneMode NewMode)
{
	UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: imp drone mode %d -> %d"), *GetName(), int32(Mode), int32(NewMode));
	Mode = NewMode;
	ApplyModeLook();
}

void AEnemyImpDrone::LightFuse(const float Seconds)
{
	Telegraph->Start(EEnemyTelegraphKind::Fuse, Seconds);
	UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: imp drone fuse lit"), *GetName());
}

void AEnemyImpDrone::ReactToWeakSpotHit(const UEnemyWeakSpotComponent& Spot, const FVector& Location)
{
	if (Spot.Kind != EEnemyWeakSpotKind::Core || IsDead())
	{
		return;
	}
	// The tank: no fuse, it goes off now.
	bExploded = true;
	Die();
	bExploded = false;
	Explode();
}

void AEnemyImpDrone::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		GetDiedDelegate().AddUObject(this, &AEnemyImpDrone::HandleDied);
		Telegraph->GetFinishedDelegate().AddUObject(this, &AEnemyImpDrone::HandleTelegraphFinished);
	}
	ApplyModeLook();
}

void AEnemyImpDrone::ApplyModeLook() const
{
	UEnemyLookComponent* Body = GetLook();
	const bool bStealth = Mode == EImpDroneMode::Stealth;
	Body->SetGroupVisible(FoldedWingsGroup, bStealth);
	Body->SetGroupVisible(OpenWingsGroup, !bStealth);
	Body->SetGroupGlow(TankGroup, bStealth ? StealthTankGlow : Mode == EImpDroneMode::Dash ? DashTankGlow : 1.f);
}

void AEnemyImpDrone::HandleDied(AEnemyCharacter* Enemy)
{
	if (bExploded)
	{
		return; // detonated: the explosion follows right away
	}
	// A fuse lit by the dash keeps burning.
	if (Telegraph->GetKind() == EEnemyTelegraphKind::Fuse)
	{
		SetLifeSpan(Telegraph->GetRemaining() + BodyAfterExplosion);
		return;
	}
	DropCore();
}

void AEnemyImpDrone::DropCore()
{
	const FVector Toss = FMath::VRand().GetSafeNormal2D() * CoreToss.X + FVector(0.0, 0.0, CoreToss.Y);
	ANeoPlasmaCore::Drop(*GetWorld(), CoreClass, FTransform(GetTankWeakSpot()->GetComponentLocation()), Toss, GetDamageScale());
	LoseCore();
}

void AEnemyImpDrone::LoseCore()
{
	bCoreGone = true;
	OnCoreGone();
	ForceNetUpdate();
}

float AEnemyImpDrone::GetDamageScale() const
{
	return GetDefault<UEnemyLevelSettings>()->GetDamageMultiplier(GetEnemyLevel());
}

const FNeoPlasmaBlast& AEnemyImpDrone::GetBlast() const
{
	return CoreClass ? CoreClass.GetDefaultObject()->Blast : GetDefault<ANeoPlasmaCore>()->Blast;
}

void AEnemyImpDrone::HandleTelegraphFinished(const EEnemyTelegraphKind Kind)
{
	if (Kind == EEnemyTelegraphKind::Fuse)
	{
		Explode();
	}
}

void AEnemyImpDrone::Explode()
{
	if (bExploded)
	{
		return;
	}
	bExploded = true;
	Telegraph->Cancel();
	if (!IsDead())
	{
		Die(); // before the blast: its own capsule must not catch it
	}
	SetLifeSpan(BodyAfterExplosion);
	LoseCore();
	GetBlast().Explode(*this, GetActorLocation(), GetDamageScale(), this);
	UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: imp drone exploded"), *GetName());
}

bool AEnemyImpDrone::IsHurt() const
{
	return GetHealth() && GetHealth()->GetHealth() < GetHealth()->GetMaxHealth();
}

#if WITH_EDITOR
EDataValidationResult AEnemyImpDrone::IsDataValid(FDataValidationContext& Context) const
{
	if (!CoreClass)
	{
		Context.AddError(INVTEXT("The drone carries nothing that goes off or falls out: Core Class."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
