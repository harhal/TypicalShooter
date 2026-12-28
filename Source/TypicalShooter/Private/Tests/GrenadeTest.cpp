// Grenade (receiver abilities R13-R15): a bouncing projectile that keeps a snapshot of everything its explosion needs,
// explodes after its fuse with the receiver's explosion behavior; v1 behavior = radial damage with falloff to the edge
// and no damage through walls. Ticking bare world, no PIE.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "Components/BoxComponent.h"
#include "Grenade/GrenadeProjectile.h"
#include "Grenade/GrenadeStats.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/TargetDummy.h"
#include "Stats/CharacterStatsAttributeSet.h"
#include "Tests/ShootingTestFixture.h"
#include "Tests/TestShooting.h"

namespace GrenadeTest
{
	ATargetDummy* SpawnDummy(const ShootingTest::FWorldFixture& F, const FVector& Location)
	{
		return F.World->SpawnActor<ATestDummy>(Location, FRotator::ZeroRotator);
	}

	float Lost(const ATargetDummy* Dummy)
	{
		return Dummy->MaxHealth - Dummy->GetHealth();
	}

	AActor* SpawnBox(const ShootingTest::FWorldFixture& F, const FVector& Location, const FVector& Extent)
	{
		AActor* Actor = F.World->SpawnActor<AActor>();
		UBoxComponent* Box = NewObject<UBoxComponent>(Actor);
		Box->SetBoxExtent(Extent);
		Box->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Actor->SetRootComponent(Box);
		Box->RegisterComponent();
		Box->SetWorldLocation(Location);
		return Actor;
	}

	FGrenadeSnapshot Snapshot(const float Damage, const float Radius, const float Fuse)
	{
		FGrenadeSnapshot Result;
		Result.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Damage);
		Result.Radius = Radius;
		Result.FuseTime = Fuse;
		FRadialDamageExplosion Radial;
		Radial.EdgeDamageShare = 0.25f;
		Result.Explosion = TInstancedStruct<FExplosionBehavior>::Make<FRadialDamageExplosion>(Radial);
		return Result;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGrenadeRadialTest, "TypicalShooter.Grenade.Explosion.Radial", ShootingTest::Flags)
bool FGrenadeRadialTest::RunTest(const FString& Parameters)
{
	using namespace GrenadeTest;
	const ShootingTest::FWorldFixture F(true);
	ATargetDummy* Near = SpawnDummy(F, FVector(100.f, 0.f, 0.f));
	ATargetDummy* Edge = SpawnDummy(F, FVector(0.f, 400.f, 0.f));
	ATargetDummy* Outside = SpawnDummy(F, FVector(0.f, -700.f, 0.f));
	ATargetDummy* Covered = SpawnDummy(F, FVector(-300.f, 0.f, 0.f));
	SpawnBox(F, FVector(-150.f, 0.f, 0.f), FVector(10.f, 300.f, 300.f));

	const FGrenadeSnapshot Grenade = Snapshot(40.f, 500.f, 1.f);
	Grenade.GetExplosion().Explode(*F.World, FVector::ZeroVector);

	TestEqual(TEXT("Near the centre: almost full damage (R15)"), Lost(Near), 40.f * (1.f - 0.75f * 0.2f), 0.01f);
	TestEqual(TEXT("Towards the edge the damage falls off to the edge share"), Lost(Edge), 40.f * (1.f - 0.75f * 0.8f), 0.01f);
	TestEqual(TEXT("Outside the radius: nothing"), Lost(Outside), 0.f);
	TestEqual(TEXT("Behind a wall: nothing (R15)"), Lost(Covered), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FExplosionShooterTest, "TypicalShooter.Shooting.Explosion.ShooterOnlyWithTheTag", ShootingTest::Flags)
bool FExplosionShooterTest::RunTest(const FString& Parameters)
{
	using namespace GrenadeTest;
	const ShootingTest::FWorldFixture F(true);
	ATargetDummy* Shooter = SpawnDummy(F, FVector(100.f, 0.f, 0.f));
	ATargetDummy* Other = SpawnDummy(F, FVector(-100.f, 0.f, 0.f));
	FShotExplosion Explosion = Snapshot(10.f, 500.f, 1.f).GetExplosion();
	Explosion.Damage.Instigator = Shooter;
	Explosion.Explode(*F.World, FVector::ZeroVector);
	TestEqual(TEXT("The one who shot is spared"), Lost(Shooter), 0.f);
	TestTrue(TEXT("... the others are not"), Lost(Other) > 0.f);
	Explosion.Damage.Tags.AddTag(ShootingTags::Damage_Trait_HurtsShooter);
	Explosion.Explode(*F.World, FVector::ZeroVector);
	TestTrue(TEXT("With the tag the shooter is hurt too"), Lost(Shooter) > 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGrenadeSnapshotTest, "TypicalShooter.Grenade.Snapshot", ShootingTest::Flags)
bool FGrenadeSnapshotTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F;
	UAbilitySystemComponent* Asc = F.SpawnWithComponent<UAbilitySystemComponent>();
	Asc->InitAbilityActorInfo(Asc->GetOwner(), Asc->GetOwner());

	FGrenadeParams Params;
	Params.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 10.f);
	Params.Radius = 400.f;
	Params.FuseTime = 1.5f;
	const FGrenadeSnapshot Plain = GrenadeStats::MakeSnapshot(Params, *Asc, 0.f);
	TestEqual(TEXT("Without stats: the base damage"), Plain.Damage.Get(ShootingTags::Damage_Type_Physical), 10.f);
	TestEqual(TEXT("... the base radius"), Plain.Radius, 400.f);
	TestEqual(TEXT("... the base fuse"), Plain.FuseTime, 1.5f);
	TestTrue(TEXT("... and the receiver's explosion behavior"), Plain.Explosion.GetPtr<FRadialDamageExplosion>() != nullptr);

	Asc->AddSpawnedAttribute(NewObject<UCharacterStatsAttributeSet>(Asc->GetOwner()));
	auto Set = [Asc](const ECharacterStat Stat, const float Value) { Asc->SetNumericAttributeBase(UCharacterStatsAttributeSet::GetAttribute(Stat), Value); };
	Set(ECharacterStat::GrenadeDamage, 50.f);
	Set(ECharacterStat::GrenadeRadius, 20.f);
	Set(ECharacterStat::CritChance, 30.f);
	Set(ECharacterStat::CritDamage, 50.f);
	Set(ECharacterStat::WeaponDamage, 100.f);
	const FGrenadeSnapshot Rolled = GrenadeStats::MakeSnapshot(Params, *Asc, 0.5f);
	TestEqual(TEXT("Grenade Damage scales the damage, Weapon Damage does not (R6, R14)"), Rolled.Damage.Get(ShootingTags::Damage_Type_Physical), 15.f);
	TestEqual(TEXT("Grenade Radius scales the radius"), Rolled.Radius, 480.f);
	const FGrenadeSnapshot Crit = GrenadeStats::MakeSnapshot(Params, *Asc, 0.1f);
	TestEqual(TEXT("One crit roll per grenade, at the throw (R10)"), Crit.Damage.Get(ShootingTags::Damage_Type_Physical), 30.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGrenadeProjectileTest, "TypicalShooter.Grenade.Projectile", ShootingTest::Flags)
bool FGrenadeProjectileTest::RunTest(const FString& Parameters)
{
	using namespace GrenadeTest;
	const ShootingTest::FWorldFixture F(true);
	SpawnBox(F, FVector(0.f, 0.f, -10.f), FVector(3000.f, 3000.f, 10.f));
	ATargetDummy* Dummy = SpawnDummy(F, FVector(250.f, 0.f, 90.f));

	const FGrenadeSnapshot Thrown = Snapshot(30.f, 400.f, 1.f);
	const TWeakObjectPtr<AGrenadeProjectile> Grenade =
		AGrenadeProjectile::Throw(F.World, FVector(0.f, 0.f, 100.f), FVector(300.f, 0.f, -400.f), Thrown, nullptr, ATestGrenade::StaticClass());
	if (!TestTrue(TEXT("The grenade is thrown"), Grenade.IsValid()))
	{
		return false;
	}
	TestEqual(TEXT("The grenade keeps the snapshot it was thrown with (R14)"), Grenade->GetShot().Explosion.Radius, 400.f);

	bool bFalling = false, bBounced = false;
	for (int32 Frame = 0; Frame < 48 && Grenade.IsValid(); ++Frame) // 0.8 s
	{
		F.Tick(1.f / 60.f);
		const float Vz = Grenade->GetVelocity().Z;
		bFalling |= Vz < -1.f;
		bBounced |= bFalling && Vz > 1.f;
	}
	if (TestTrue(TEXT("The grenade lives until its fuse ends"), Grenade.IsValid()))
	{
		TestTrue(TEXT("It bounces off the floor (R13)"), bBounced);
		TestTrue(FString::Printf(TEXT("It stays above the floor (z %.0f)"), Grenade->GetActorLocation().Z), Grenade->GetActorLocation().Z > 0.f);
		TestEqual(TEXT("No damage before the explosion"), Lost(Dummy), 0.f);
	}

	F.Tick(0.4f);
	TestFalse(TEXT("The grenade explodes after its fuse (R15)"), Grenade.IsValid());
	TestTrue(FString::Printf(TEXT("The explosion hurts the dummy nearby (%.1f)"), Lost(Dummy)), Lost(Dummy) > 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGrenadeThrowDirectionTest, "TypicalShooter.Grenade.ThrowDirection", ShootingTest::Flags)
bool FGrenadeThrowDirectionTest::RunTest(const FString& Parameters)
{
	using namespace GrenadeTest;
	const ShootingTest::FWorldFixture F(true);
	// The throw velocity is a world velocity, whatever way the thrower faces (not turned again by the spawn rotation).
	for (const FVector& Velocity : { FVector(0.f, 600.f, 300.f), FVector(-500.f, -500.f, 200.f), FVector(400.f, 0.f, 0.f) })
	{
		const AGrenadeProjectile* Grenade =
			AGrenadeProjectile::Throw(F.World, FVector(0.f, 0.f, 1000.f), Velocity, Snapshot(30.f, 400.f, 1.f), nullptr, ATestGrenade::StaticClass());
		if (TestNotNull(TEXT("The grenade is thrown"), Grenade))
		{
			TestTrue(FString::Printf(TEXT("Thrown with %s, flies with %s"), *Velocity.ToCompactString(),
				*Grenade->GetVelocity().ToCompactString()), Grenade->GetVelocity().Equals(Velocity, 0.1f));
		}
	}
	return true;
}

#endif
