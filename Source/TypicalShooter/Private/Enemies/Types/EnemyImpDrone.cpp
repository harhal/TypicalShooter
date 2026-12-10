#include "Enemies/Types/EnemyImpDrone.h"

#include "Components/CapsuleComponent.h"
#include "Enemies/EnemyLevelSettings.h"
#include "Enemies/Types/EnemyExplosion.h"
#include "Enemies/Types/EnemyLookComponent.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "Shooting/AttackGameplayAbility.h"
#include "Shooting/HealthComponent.h"
#include "TypicalShooter.h"

namespace EnemyImpDroneTuning
{
	constexpr float Radius = 30.f;
	constexpr float HalfHeight = 30.f;
	constexpr float StealthSpeedFactor = 0.5f;
	constexpr float MaxHealth = 30.f;
	/** The body stays this long after the explosion (the fuse runs on the dead drone). */
	constexpr float BodyAfterExplosion = 0.2f;
}

AEnemyImpDrone::AEnemyImpDrone()
{
	using namespace EnemyImpDroneTuning;
	GetLook()->Look = EnemyLooks::ImpDrone();
	Telegraph = CreateDefaultSubobject<UEnemyTelegraphComponent>(TEXT("Telegraph"));
	Telegraph->MarkerOffset = FVector(0.f, 0.f, HalfHeight + 20.f);

	GetCapsuleComponent()->InitCapsuleSize(Radius, HalfHeight);
	GetHealth()->MaxHealth = EnemyImpDroneTuning::MaxHealth;
	// No head: the zone is its tank, in the middle of the body (R25: a hit detonates it).
	GetHeadWeakSpot()->Kind = EEnemyWeakSpotKind::Core;
	GetHeadWeakSpot()->SetSphereRadius(14.f);
	GetHeadWeakSpot()->SetRelativeLocation(FVector::ZeroVector);
	GetCharacterMovement()->MaxWalkSpeed *= StealthSpeedFactor;

	AllowedRoles = {EEnemyRole::Pressure, EEnemyRole::Flank};
	RoleBandOverrides.Add(EEnemyRole::Pressure, FEnemyDistanceBand(200.f, 600.f));
	RoleBandOverrides.Add(EEnemyRole::Flank, FEnemyDistanceBand(200.f, 600.f));
	bCanRetreat = false;
	CoverUse = FEnemyCoverUseByRole();
	CoverUse.Pressure = EEnemyCoverUse::Never;
	CoverUse.Flank = EEnemyCoverUse::Never;
	CoverUse.Cover = EEnemyCoverUse::Never;
	AttackAbility = nullptr; // it explodes, it does not shoot
	AttackStats.Reset();
}

void AEnemyImpDrone::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AEnemyImpDrone, Mode);
}

bool AEnemyImpDrone::CanAttack(const AActor* Target) const
{
	if (Mode != EImpDroneMode::Active || IsDead() || !Target
		|| FVector::Dist(GetActorLocation(), Target->GetActorLocation()) > DashDistance)
	{
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ImpDroneDash), false, this);
	FHitResult Hit;
	return !GetWorld()->LineTraceSingleByChannel(Hit, GetActorLocation(), Target->GetActorLocation(), ECC_Visibility, Params)
		|| Hit.GetActor() == Target;
}

void AEnemyImpDrone::UpdateAttack(const AActor* Target, const bool bMayAttack)
{
	if (IsDead() || !Target)
	{
		return;
	}
	AttackTarget = Target;
	ImpDroneModes::FInput In;
	In.Mode = Mode;
	In.DistanceToTarget = FVector::Dist(GetActorLocation(), Target->GetActorLocation());
	In.bDamaged = IsHurt();
	In.bMayAttack = bMayAttack;
	In.ActivateDistance = ActivateDistance;
	In.DashDistance = DashDistance;
	const EImpDroneMode NewMode = ImpDroneModes::Next(In);
	if (NewMode != Mode)
	{
		EnterMode(NewMode);
	}
}

void AEnemyImpDrone::EnterMode(const EImpDroneMode NewMode)
{
	UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: imp drone mode %d -> %d"), *GetName(), int32(Mode), int32(NewMode));
	const EImpDroneMode OldMode = Mode;
	Mode = NewMode;
	ApplyModeLook();
	if (OldMode == EImpDroneMode::Stealth && NewMode == EImpDroneMode::Active)
	{
		// Takes off: no navigation in the air, it steers itself (Fly).
		if (AController* OwnController = GetController())
		{
			OwnController->StopMovement();
		}
		GetCharacterMovement()->SetMovementMode(MOVE_Flying);
		GetCharacterMovement()->MaxFlySpeed = Flight.Speed;
		TakeOffTime = GetWorld()->GetTimeSeconds();
		FlightPhase = FMath::FRandRange(0.f, UE_TWO_PI);
	}
	else if (NewMode == EImpDroneMode::Dash)
	{
		StartHover();
	}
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
	Body->SetGroupVisible(EnemyLooks::WingsFolded, bStealth);
	Body->SetGroupVisible(EnemyLooks::WingsOpen, !bStealth);
	Body->SetGroupGlow(EnemyLooks::Tank, bStealth ? StealthTankGlow : Mode == EImpDroneMode::Dash ? DashTankGlow : 1.f);
}

void AEnemyImpDrone::HandleDied(AEnemyCharacter* Enemy)
{
	if (bExploded)
	{
		return; // detonated: the explosion follows right away
	}
	// A fuse lit by the dash keeps burning; otherwise the death fuse.
	if (Telegraph->GetKind() != EEnemyTelegraphKind::Fuse)
	{
		Telegraph->Start(EEnemyTelegraphKind::Fuse, DeathFuseTime);
	}
	SetLifeSpan(Telegraph->GetRemaining() + EnemyImpDroneTuning::BodyAfterExplosion);
}

void AEnemyImpDrone::HandleTelegraphFinished(const EEnemyTelegraphKind Kind)
{
	if (Kind == EEnemyTelegraphKind::Fuse)
	{
		Explode();
	}
	else if (Kind == EEnemyTelegraphKind::WindUp && DashStage == EDashStage::Hover && !IsDead())
	{
		StartDash();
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
	SetLifeSpan(EnemyImpDroneTuning::BodyAfterExplosion);
	const float Damage = ExplosionDamage * GetDefault<UEnemyLevelSettings>()->GetDamageMultiplier(GetEnemyLevel());
	EnemyExplosion::Explode(*GetWorld(), GetActorLocation(), ExplosionRadius, Damage, this);
	UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: imp drone exploded"), *GetName());
}

bool AEnemyImpDrone::IsHurt() const
{
	return GetHealth() && GetHealth()->GetHealth() < GetHealth()->GetMaxHealth();
}
