#include "Tests/TestEnemies.h"

#include "Animation/DeathRagdollComponent.h"
#include "Components/CapsuleComponent.h"
#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "Enemies/Types/BufferBodyComponent.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Shooting/HealthComponent.h"
#include "Shooting/ShotAim.h"
#include "Tests/TestShooting.h"

namespace TestEnemiesPrivate
{
	/** What every enemy has: health, a muzzle, a head, staggering, avoidance. */
	void SetUp(AEnemyCharacter& Enemy)
	{
		Enemy.DeathLifeSpan = 0.1f;
		Enemy.GetHealth()->MaxHealth = 60.f;
		if (USceneComponent* Muzzle = Cast<USceneComponent>(Enemy.GetDefaultSubobjectByName(TEXT("Muzzle"))))
		{
			Muzzle->SetRelativeLocation(FVector(50.f, 0.f, 50.f));
		}
		Enemy.GetHeadWeakSpot()->SetSphereRadius(16.f);
		Enemy.GetHeadWeakSpot()->SetRelativeLocation(FVector(0.f, 0.f, Enemy.GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() - 18.f));
		FEnemyStaggerSettings& Stagger = Enemy.GetStagger()->Settings;
		Stagger.Threshold = 0.25f;
		Stagger.Window = 1.f;
		Stagger.Duration = 0.8f;
		Stagger.Cooldown = 2.f;
		if (UDeathRagdollComponent* Ragdoll = Cast<UDeathRagdollComponent>(Enemy.GetDefaultSubobjectByName(TEXT("Death Ragdoll"))))
		{
			Ragdoll->ImpulseSpeed = 400.f;
			Ragdoll->RagdollProfile = TEXT("Ragdoll");
		}
		UCharacterMovementComponent* Movement = Enemy.GetCharacterMovement();
		Movement->AvoidanceConsiderationRadius = 400.f;
		Movement->AvoidanceWeight = 0.5f;
		Movement->RotationRate = FRotator(0.f, 540.f, 0.f);
	}

	void SetWeakSpot(AEnemyCharacter& Enemy, const TCHAR* Name, const FVector& Location)
	{
		if (UEnemyWeakSpotComponent* Spot = Cast<UEnemyWeakSpotComponent>(Enemy.GetDefaultSubobjectByName(Name)))
		{
			Spot->SetSphereRadius(10.f);
			Spot->SetRelativeLocation(Location);
		}
	}
}

FEnemyStandSettings TestEnemies::StandSettings()
{
	FEnemyStandSettings Settings;
	Settings.MinDistance = 800.f;
	Settings.MaxDistance = 1600.f;
	Settings.JitterDegrees = 20.f;
	Settings.FlankDegrees = 60.f;
	Settings.AcceptanceRadius = 100.f;
	Settings.ArcStepDegrees = 45.f;
	Settings.RepathInterval = 1.5f;
	return Settings;
}

ATestEnemy::ATestEnemy(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	TestEnemiesPrivate::SetUp(*this);
	AttackAbility = UTestAttackAbility::StaticClass();
	using A = EAttackAttribute;
	AttackStats = {
		{ A::FireEndDistance, 5000.f }, { A::ShotsPerBurst, 3.f }, { A::ShotInterval, 0.15f }, { A::BurstInterval, 1.5f },
		{ A::ProjectileSpeed, 2500.f }, { A::DamagePhysical, 4.f },
		{ A::SpreadPerShot, 0.5f }, { A::SpreadMax, 2.f }, { A::SpreadRecovery, 4.f } };
}

ATestHazardZone::ATestHazardZone()
{
	DamageInterval = 0.25f;
	ReachHeight = 200.f;
	Thickness = 2.f;
	MarkGlow = 1.f;
	BurnGlow = 8.f;
	MarkStartShare = 0.5f;
}

ATestEnemyBuffer::ATestEnemyBuffer()
{
	TestEnemiesPrivate::SetUp(*this);
	TestEnemiesPrivate::SetWeakSpot(*this, TEXT("Emitter"), FVector(20.f, 0.f, 20.f));
	LinkRadius = 1500.f;
	LinkDamageScale = 0.5f;
	LinkCheckInterval = 0.1f;
	RelinkCooldown = 3.f;
	FBufferChairSpringSettings& Rocking = GetBody()->Rocking;
	Rocking.Frequency = 1.5f;
	Rocking.Damping = 0.2f;
	Rocking.PushPerDamage = 6.f;
	Rocking.MaxTilt = 20.f;
	Rocking.FollowerFrequency = 1.f;
	Rocking.FollowerDamping = 0.3f;
}

ATestEnemyCaster::ATestEnemyCaster()
{
	TestEnemiesPrivate::SetUp(*this);
	CastRange = 1800.f;
	MarkDelay = 1.f;
	ZoneRadius = 250.f;
	ZoneTime = 3.f;
	ZoneDamagePerSecond = 10.f;
	CastCooldown = 3.f;
	FloorProbe = 1000.f;
	ZoneClass = ATestHazardZone::StaticClass();
}

ATestEnemyCyberDog::ATestEnemyCyberDog()
{
	TestEnemiesPrivate::SetUp(*this);
	GetCapsuleComponent()->InitCapsuleSize(40.f, 45.f);
	GetHeadWeakSpot()->SetSphereRadius(14.f);
	GetHeadWeakSpot()->SetRelativeLocation(FVector(24.f, 0.f, 25.f));
	GetCharacterMovement()->MaxWalkSpeed *= 1.6f;
	RoleBandOverrides.Add(EEnemyRole::Pressure, FEnemyDistanceBand(0.f, 150.f));
	RoleBandOverrides.Add(EEnemyRole::Flank, FEnemyDistanceBand(0.f, 150.f));
	LeapRange = 500.f;
	WindUpTime = 0.6f;
	LungeSpeed = 1500.f;
	MinLungeTime = 0.05f;
	LungeStopShare = 0.5f;
	MaxLungeTime = 0.5f;
	BiteReach = 130.f;
	BiteHalfAngle = 50.f;
	BiteDamage = 15.f;
	RecoverTime = 1.2f;
	AnimTuning.IdleSpeed = 20.f;
	AnimTuning.RunSpeed = 300.f;
	AnimTuning.WalkClipSpeed = 150.f;
	AnimTuning.RunClipSpeed = 600.f;
	AnimTuning.MinRate = 0.6f;
	AnimTuning.MaxRate = 1.8f;
	AnimTuning.BlendTime = 0.15f;
}

ATestEnemyHacker::ATestEnemyHacker()
{
	TestEnemiesPrivate::SetUp(*this);
	TestEnemiesPrivate::SetWeakSpot(*this, TEXT("Antenna"), FVector(-16.f, 0.f, 45.f));
	ChannelRange = 1800.f;
	ChannelTime = 3.f;
	ChannelDamagePerSecond = 4.f;
	DamageInterval = 0.25f;
	ChannelBreakDamage = 20.f;
	ChannelGraceTime = 0.5f;
	ChannelCooldown = 4.f;
	HackDuration = 4.f;
}

ATestEnemyImpDrone::ATestEnemyImpDrone()
{
	TestEnemiesPrivate::SetUp(*this);
	GetCapsuleComponent()->InitCapsuleSize(30.f, 30.f);
	GetHealth()->MaxHealth = 30.f;
	GetHeadWeakSpot()->SetSphereRadius(14.f);
	GetHeadWeakSpot()->SetRelativeLocation(FVector::ZeroVector);
	GetCharacterMovement()->MaxWalkSpeed *= 0.5f;
	RoleBandOverrides.Add(EEnemyRole::Pressure, FEnemyDistanceBand(200.f, 600.f));
	RoleBandOverrides.Add(EEnemyRole::Flank, FEnemyDistanceBand(200.f, 600.f));
	ActivateDistance = 900.f;
	DeathFuseTime = 0.5f;
	StealthTankGlow = 0.2f;
	DashTankGlow = 2.5f;
	ExplosionRadius = 350.f;
	ExplosionDamage = 35.f;
	ExplosionEdgeShare = 0.25f;
	BodyAfterExplosion = 0.2f;
	DashDistance = 500.f;
	DashWindUp = 0.5f;
	DashSpeed = 1600.f;
	MinDashTime = 0.05f;
	MaxDashTime = 0.6f;
	GoalReach = 40.f;
	ContactDistance = 100.f;
	FuseTime = 0.5f;
	Flight.Speed = 700.f;
	Flight.Acceleration = 1500.f;
	Flight.MinHeight = 150.f;
	Flight.MaxHeight = 350.f;
	Flight.HeightPeriod = 1.6f;
	Flight.SidePeriod = 2.3f;
	Flight.SideAmplitude = 200.f;
	Flight.HoverDistance = 350.f;
	Flight.ApproachGain = 3.f;
	Flight.FloorProbe = 3000.f;
	Flight.HeadOnShare = 0.5f;
	Flight.PushShare = 0.2f;
	Flight.MinDriftSpeed = 50.f;
	Flight.LookAhead = 250.f;
}

ATestEnemySummoner::ATestEnemySummoner()
{
	TestEnemiesPrivate::SetUp(*this);
	MinionClass = ATestEnemyCyberDog::StaticClass();
	CircleClass = ATestHazardZone::StaticClass();
	SummonCount = 2;
	MaxMinions = 4;
	RitualTime = 2.5f;
	RitualCooldown = 6.f;
	SummonRadius = 250.f;
	RingShare = 0.8f;
	SummonRange = 3000.f;
}
