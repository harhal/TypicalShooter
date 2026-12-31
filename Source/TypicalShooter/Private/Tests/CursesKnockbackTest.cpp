// Knockback curse: a cursed shot pushes its target away from the shooter, a cursed explosion pushes everyone it hits away from
// the centre, a hit stopped by a cursed shield pushes pawns around its owner away. Ticking bare world with a floor, no PIE.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Curses/CurseBehavior.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotExplosion.h"
#include "Shooting/ShotProjectile.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/TestShooting.h"

namespace CursesKnockbackTest
{
	/** 900 cm/s away, 250 up; a stopped hit reaches 400 cm. */
	TInstancedStruct<FCurseBehavior> Knockback()
	{
		FKnockbackCurse Curse;
		Curse.Speed = 900.f;
		Curse.Lift = 250.f;
		Curse.ShieldRadius = 400.f;
		return TInstancedStruct<FCurseBehavior>::Make<FKnockbackCurse>(Curse);
	}

	/** AI character standing at Location with a plain damage receiver. */
	ACharacter* SpawnTarget(const ShootingTest::FWorldFixture& F, const FVector& Location)
	{
		ACharacter* Target = F.World->SpawnActor<ACharacter>(Location, FRotator::ZeroRotator);
		Target->SpawnDefaultController();
		USimpleDamageReceiverComponent* Receiver = NewObject<USimpleDamageReceiverComponent>(Target);
		Receiver->MaxDurability = 1000.f;
		Receiver->RegisterComponent();
		return Target;
	}

	/** Horizontal speed of Character along Direction after the pending launch is applied. */
	float SpeedAlong(const ShootingTest::FWorldFixture& F, const ACharacter* Character, const FVector& Direction)
	{
		F.Tick(1.f / 30.f);
		return FVector::DotProduct(Character->GetCharacterMovement()->Velocity, Direction);
	}

	FShotDamage Physical(const float Amount)
	{
		FShotDamage Damage;
		Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Amount);
		return Damage;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCursesKnockbackWeaponTest, "TypicalShooter.Curses.Knockback.Weapon", ShootingTest::Flags)
bool FCursesKnockbackWeaponTest::RunTest(const FString& Parameters)
{
	using namespace CursesKnockbackTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	ACharacter* Target = SpawnTarget(F, FVector(600.f, 0.f, 100.f));
	F.Tick(0.5f);

	FProjectileShotParams Params = TestShooting::ShotParams();
	Params.Damage = Physical(1.f);
	Params.Speed = 20000.f;
	Params.Curse = Knockback();
	const FVector Forward = FVector::ForwardVector;
	AShotProjectile::SpawnShot(F.World, ATestShotProjectile::StaticClass(), FTransform(FVector(0.f, 0.f, 100.f)), Params);
	F.Tick(0.1f);
	const float Speed = SpeedAlong(F, Target, Forward);
	TestTrue(FString::Printf(TEXT("The hit pushes the target along the shot (%.0f cm/s)"), Speed), Speed > 300.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCursesKnockbackGrenadeTest, "TypicalShooter.Curses.Knockback.Grenade", ShootingTest::Flags)
bool FCursesKnockbackGrenadeTest::RunTest(const FString& Parameters)
{
	using namespace CursesKnockbackTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	ACharacter* Right = SpawnTarget(F, FVector(300.f, 500.f, 100.f));
	ACharacter* Left = SpawnTarget(F, FVector(-300.f, 500.f, 100.f));
	F.Tick(0.5f);

	FShotExplosion Explosion;
	Explosion.Damage = Physical(5.f);
	Explosion.Radius = 600.f;
	Explosion.Behavior = TInstancedStruct<FExplosionBehavior>::Make<FRadialDamageExplosion>();
	const TInstancedStruct<FCurseBehavior> Curse = Knockback();
	Explosion.Explode(*F.World, FVector(0.f, 500.f, 100.f), Curse.GetPtr<FCurseBehavior>());

	TestTrue(TEXT("The explosion pushes everyone it hits away from the centre"),
		SpeedAlong(F, Right, FVector::ForwardVector) > 300.f && SpeedAlong(F, Left, -FVector::ForwardVector) > 300.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCursesKnockbackShieldTest, "TypicalShooter.Curses.Knockback.Shield", ShootingTest::Flags)
bool FCursesKnockbackShieldTest::RunTest(const FString& Parameters)
{
	using namespace CursesKnockbackTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	ACharacter* Shielded = SpawnTarget(F, FVector(0.f, 0.f, 100.f));
	const FVector Owner = Shielded->GetActorLocation();
	ACharacter* Near = SpawnTarget(F, Owner + FVector(0.f, 250.f, 0.f));
	ACharacter* Far = SpawnTarget(F, Owner + FVector(0.f, -1000.f, 0.f));
	F.Tick(0.5f);

	Knockback().Get().OnShieldBlock(*Shielded);

	TestTrue(TEXT("A blocked hit pushes pawns around the owner away"), SpeedAlong(F, Near, FVector::RightVector) > 300.f);
	TestTrue(TEXT("... but not those beyond the radius"), FMath::Abs(SpeedAlong(F, Far, FVector::RightVector)) < 1.f);
	TestTrue(TEXT("... and not the owner"), Shielded->GetCharacterMovement()->Velocity.Size2D() < 1.f);
	return true;
}

#endif
