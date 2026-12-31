#include "Tests/TestShooting.h"

#include "Components/CapsuleComponent.h"
#include "Components/SphereComponent.h"
#include "Shooting/ShotProjectileMovementComponent.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotCollision.h"

namespace TestShootingPrivate
{
	void SetUpCollision(AActor& Projectile, const float Radius)
	{
		USphereComponent* Sphere = CastChecked<USphereComponent>(Projectile.GetRootComponent());
		Sphere->InitSphereRadius(Radius);
		Sphere->SetCollisionProfileName(TEXT("Projectile"));
		ShotCollision::Apply(*Sphere);
	}
}

FProjectileShotParams TestShooting::ShotParams(const float DamageLoss)
{
	FProjectileShotParams Params;
	Params.DamageLossPerHit = DamageLoss;
	if (DamageLoss < 1.f)
	{
		Params.Damage.Tags.AddTag(ShootingTags::Damage_Trait_Piercing);
	}
	Params.Speed = 5000.f;
	Params.MaxTravelDistance = 10000.f;
	return Params;
}

FProjectileShotParams TestShooting::GrenadeParams(const float Damage, const float Radius, const float FuseTime)
{
	FProjectileShotParams Params;
	Params.Explosion.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Damage);
	Params.Explosion.Radius = Radius;
	FRadialDamageExplosion Radial;
	Radial.EdgeDamageShare = 0.25f;
	Params.Explosion.Behavior = TInstancedStruct<FExplosionBehavior>::Make<FRadialDamageExplosion>(Radial);
	Params.FuseTime = FuseTime;
	Params.GravityScale = 1.f;
	return Params;
}

ATestShotProjectile::ATestShotProjectile()
{
	TestShootingPrivate::SetUpCollision(*this, 5.f);
	StuckLifetime = 5.f;
}

ATestGrenade::ATestGrenade()
{
	TestShootingPrivate::SetUpCollision(*this, 8.f);
	Movement->Bounciness = 0.3f;
	Movement->Friction = 0.6f;
	Movement->BounceVelocityStopSimulatingThreshold = 20.f;
}

ATestDummy::ATestDummy()
{
	MaxHealth = 100.f;
	HealthFormat = INVTEXT("{0} / {1}");
	CastChecked<UCapsuleComponent>(GetRootComponent())->InitCapsuleSize(40.f, 90.f);
}

UTestAttackAbility::UTestAttackAbility()
{
	ProjectileClass = ATestShotProjectile::StaticClass();
}

UTestShotgunAbility::UTestShotgunAbility()
{
	Pattern.Offsets = {
		FVector2D(0.f, 0.f),
		FVector2D(3.f, 0.f), FVector2D(1.5f, 2.6f), FVector2D(-1.5f, 2.6f),
		FVector2D(-3.f, 0.f), FVector2D(-1.5f, -2.6f), FVector2D(1.5f, -2.6f) };
}
