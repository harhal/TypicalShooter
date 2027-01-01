// Knockback curse: a cursed shot pushes its target away from the shooter, a cursed explosion pushes everyone it hits away from
// the centre, a hit stopped by a cursed shield pushes pawns around its owner away. An enemy is pushed up to its limit (push and
// stun R17) and keeps its own movement, any other character takes the push whole. Ticking bare world with a floor, no PIE.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Curses/CurseBehavior.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Push/PushableComponent.h"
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

	constexpr float Limit = 400.f;

	/** An enemy standing at Location that accepts less than the curse pushes with. */
	AEnemyCharacter* SpawnEnemy(const ShootingTest::FWorldFixture& F, const FVector& Location)
	{
		AEnemyCharacter* Enemy = EnemiesTest::SpawnEnemy(F, Location);
		Enemy->GetPushable()->Settings.PushLimit = Limit;
		return Enemy;
	}

	/** Pushed hard, but not over the limit. */
	bool IsAtLimit(const float Speed)
	{
		return Speed > 0.8f * Limit && Speed <= Limit;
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

	/** Horizontal speed of Character along Direction after the push is applied. */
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
	AEnemyCharacter* Target = SpawnEnemy(F, FVector(600.f, 0.f, 0.f));
	const auto Run = [&F, Target](const int32 Frames) // across the shot
	{
		for (int32 Frame = 0; Frame < Frames; ++Frame)
		{
			Target->AddMovementInput(FVector::RightVector);
			F.Tick(1.f / 60.f);
		}
	};
	Run(30);

	FProjectileShotParams Params = TestShooting::ShotParams();
	Params.Damage = Physical(1.f);
	Params.Speed = 20000.f;
	Params.Curse = Knockback();
	const FVector Forward = FVector::ForwardVector;
	AShotProjectile::SpawnShot(F.World, ATestShotProjectile::StaticClass(), FTransform(FVector(0.0, Target->GetActorLocation().Y, 100.0)), Params);
	float Speed = 0.f;
	for (int32 Frame = 0; Frame < 12; ++Frame)
	{
		Run(1);
		Speed = FMath::Max(Speed, static_cast<float>(Target->GetVelocity() | Forward));
	}
	TestTrue(FString::Printf(TEXT("The hit pushes the target along the shot up to its limit (%.0f cm/s)"), Speed), IsAtLimit(Speed));
	TestTrue(TEXT("... and it runs on"), (Target->GetVelocity() | FVector::RightVector) > 100.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCursesKnockbackGrenadeTest, "TypicalShooter.Curses.Knockback.Grenade", ShootingTest::Flags)
bool FCursesKnockbackGrenadeTest::RunTest(const FString& Parameters)
{
	using namespace CursesKnockbackTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	ACharacter* Right = SpawnEnemy(F, FVector(300.f, 500.f, 0.f));
	ACharacter* Left = SpawnTarget(F, FVector(-300.f, 500.f, 100.f));
	F.Tick(0.5f);

	FShotExplosion Explosion;
	Explosion.Damage = Physical(5.f);
	Explosion.Radius = 600.f;
	Explosion.Behavior = TInstancedStruct<FExplosionBehavior>::Make<FRadialDamageExplosion>();
	const TInstancedStruct<FCurseBehavior> Curse = Knockback();
	Explosion.Explode(*F.World, FVector(0.f, 500.f, 100.f), Curse.GetPtr<FCurseBehavior>());

	const float RightSpeed = SpeedAlong(F, Right, FVector::ForwardVector);
	const float LeftSpeed = FVector::DotProduct(Left->GetCharacterMovement()->Velocity, -FVector::ForwardVector);
	TestTrue(FString::Printf(TEXT("The explosion pushes an enemy away from the centre up to its limit (%.0f)"), RightSpeed), IsAtLimit(RightSpeed));
	TestTrue(FString::Printf(TEXT("... and any other character with all of its strength (%.0f)"), LeftSpeed), LeftSpeed > 2.f * Limit);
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
	ACharacter* Near = SpawnEnemy(F, FVector(0.f, 250.f, 0.f));
	ACharacter* Far = SpawnEnemy(F, FVector(0.f, -1000.f, 0.f));
	F.Tick(0.5f);

	Knockback().Get().OnShieldBlock(*Shielded);

	TestTrue(TEXT("A blocked hit pushes enemies around the owner away up to their limit"), IsAtLimit(SpeedAlong(F, Near, FVector::RightVector)));
	TestTrue(TEXT("... but not those beyond the radius"), FMath::Abs(SpeedAlong(F, Far, FVector::RightVector)) < 1.f);
	TestTrue(TEXT("... and not the owner"), Shielded->GetCharacterMovement()->Velocity.Size2D() < 1.f);
	return true;
}

#endif
