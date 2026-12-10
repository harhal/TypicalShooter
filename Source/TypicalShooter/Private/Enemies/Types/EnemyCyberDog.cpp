#include "Enemies/Types/EnemyCyberDog.h"

#include "Components/CapsuleComponent.h"
#include "Enemies/EnemyLevelSettings.h"
#include "Enemies/Types/EnemyMeleeBite.h"
#include "Enemies/Types/EnemyLookComponent.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamage.h"
#include "Shooting/ShotDamageReceiver.h"

namespace EnemyCyberDogTuning
{
	constexpr float Radius = 40.f;
	constexpr float HalfHeight = 45.f;
	constexpr float SpeedFactor = 1.6f;
	/** The lunge stops this close to where the target stood (fraction of BiteReach). */
	constexpr float LungeStopFraction = 0.5f;
}

AEnemyCyberDog::AEnemyCyberDog()
{
	using namespace EnemyCyberDogTuning;
	GetLook()->Look = EnemyLooks::CyberDog();
	Telegraph = CreateDefaultSubobject<UEnemyTelegraphComponent>(TEXT("Telegraph"));
	Telegraph->MarkerOffset = FVector(0.f, 0.f, HalfHeight + 25.f);

	// Low and long: a small capsule, the head at its front top (inside the capsule, so a capsule hit finds it).
	GetCapsuleComponent()->InitCapsuleSize(Radius, HalfHeight);
	GetHeadWeakSpot()->SetSphereRadius(14.f);
	GetHeadWeakSpot()->SetRelativeLocation(FVector(Radius - 16.f, 0.f, HalfHeight - 20.f));
	GetCharacterMovement()->MaxWalkSpeed *= SpeedFactor;

	AllowedRoles = {EEnemyRole::Pressure, EEnemyRole::Flank};
	RoleBandOverrides.Add(EEnemyRole::Pressure, FEnemyDistanceBand(0.f, 150.f));
	RoleBandOverrides.Add(EEnemyRole::Flank, FEnemyDistanceBand(0.f, 150.f));
	AttackAbility = nullptr; // it bites, it does not shoot
	AttackStats.Reset();
}

bool AEnemyCyberDog::CanAttack(const AActor* Target) const
{
	if (!Target || FVector::Dist2D(GetActorLocation(), Target->GetActorLocation()) > LeapRange)
	{
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CyberDogLeap), false, this);
	FHitResult Hit;
	return !GetWorld()->LineTraceSingleByChannel(Hit, GetActorLocation(), Target->GetActorLocation(), ECC_Visibility, Params)
		|| Hit.GetActor() == Target;
}

void AEnemyCyberDog::UpdateAttack(const AActor* Target, const bool bMayAttack)
{
	// Once crouched it is committed: the lunge goes on even if the token is gone (predictable for the player).
	if (MeleeState == EEnemyMeleeState::Idle && bMayAttack && !IsDead() && CanAttack(Target))
	{
		StartWindUp(Target);
	}
}

void AEnemyCyberDog::StopAttack()
{
	Telegraph->Cancel();
	if (MeleeState == EEnemyMeleeState::Lunge)
	{
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}
	MeleeState = EEnemyMeleeState::Idle;
	AttackTarget.Reset();
}

void AEnemyCyberDog::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority())
	{
		return;
	}
	if (MeleeState == EEnemyMeleeState::Lunge)
	{
		const bool bArrived = FVector::Dist2D(GetActorLocation(), LungeGoal) <= EnemyCyberDogTuning::LungeStopFraction * BiteReach;
		if (bArrived || Now() >= StateEnd)
		{
			EndLunge();
		}
		else
		{
			GetCharacterMovement()->Velocity = LungeDirection * LungeSpeed;
		}
	}
	else if (MeleeState == EEnemyMeleeState::Recover)
	{
		if (Now() >= StateEnd)
		{
			MeleeState = EEnemyMeleeState::Idle;
		}
		else
		{
			GetCharacterMovement()->StopMovementKeepPathing(); // stands still: the moment to shoot it
		}
	}
}

void AEnemyCyberDog::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		Telegraph->GetFinishedDelegate().AddUObject(this, &AEnemyCyberDog::HandleTelegraphFinished);
	}
}

void AEnemyCyberDog::StartWindUp(const AActor* Target)
{
	MeleeState = EEnemyMeleeState::WindUp;
	AttackTarget = Target;
	GetCharacterMovement()->StopMovementImmediately();
	const FVector ToTarget = (Target->GetActorLocation() - GetActorLocation()) * FVector(1.f, 1.f, 0.f);
	if (!ToTarget.IsNearlyZero())
	{
		SetActorRotation(ToTarget.Rotation());
	}
	Telegraph->Start(EEnemyTelegraphKind::WindUp, WindUpTime, FVector::ZeroVector, const_cast<AActor*>(Target));
}

void AEnemyCyberDog::HandleTelegraphFinished(const EEnemyTelegraphKind Kind)
{
	if (Kind == EEnemyTelegraphKind::WindUp && MeleeState == EEnemyMeleeState::WindUp)
	{
		StartLunge();
	}
}

void AEnemyCyberDog::StartLunge()
{
	// Straight at where the target stands now; it does not follow a target that steps aside.
	const AActor* Target = AttackTarget.Get();
	LungeGoal = Target ? Target->GetActorLocation() : GetActorLocation() + GetActorForwardVector() * LeapRange;
	const FVector ToGoal = (LungeGoal - GetActorLocation()) * FVector(1.f, 1.f, 0.f);
	LungeDirection = ToGoal.IsNearlyZero() ? GetActorForwardVector() : ToGoal.GetSafeNormal();
	SetActorRotation(LungeDirection.Rotation());
	const float Length = FMath::Max(ToGoal.Size() - EnemyCyberDogTuning::LungeStopFraction * BiteReach, 0.f);
	StateEnd = Now() + FMath::Clamp(Length / LungeSpeed, 0.05f, MaxLungeTime);
	MeleeState = EEnemyMeleeState::Lunge;
	GetCharacterMovement()->SetMovementMode(MOVE_Flying); // no friction or gravity: a straight dash at full speed
	GetCharacterMovement()->Velocity = LungeDirection * LungeSpeed;
}

void AEnemyCyberDog::EndLunge()
{
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	Bite();
	MeleeState = EEnemyMeleeState::Recover;
	StateEnd = Now() + RecoverTime;
}

void AEnemyCyberDog::Bite() const
{
	AActor* Target = const_cast<AActor*>(AttackTarget.Get());
	if (!Target || !EnemyMeleeBite::CanBite(GetActorLocation(), LungeDirection, Target->GetActorLocation(), BiteReach, BiteHalfAngle))
	{
		return;
	}
	if (IShotDamageReceiver* Receiver = IShotDamageReceiver::FindOnActor(Target))
	{
		FShotDamage Damage;
		Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, BiteDamage * GetDefault<UEnemyLevelSettings>()->GetDamageMultiplier(GetEnemyLevel()));
		Damage.Instigator = const_cast<AEnemyCyberDog*>(this);
		Receiver->ReceiveShotDamage(Damage, FHitResult());
	}
}

double AEnemyCyberDog::Now() const
{
	return GetWorld()->GetTimeSeconds();
}
