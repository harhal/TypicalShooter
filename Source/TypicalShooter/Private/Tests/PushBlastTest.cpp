// A blast pushes and stuns away from its centre, weaker towards the edge like its damage (push and stun R16, R18); NeoPlasma and the
// enemies' own blasts do too. Ticking bare world with a floor.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "Enemies/Types/EnemyExplosion.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NeoPlasma/NeoPlasmaBlast.h"
#include "Push/PushableComponent.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotExplosion.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "Tests/EnemiesTestFixture.h"

namespace PushBlastTest
{
	constexpr float Radius = 600.f;
	constexpr float Strength = 1000.f;
	/** Where everybody stands, and the blast at their height. */
	const FVector Center(0.0, 0.0, 100.0);

	FHitPush MakePush(const float Stun = 0.f)
	{
		return { Strength, Stun };
	}

	struct FBlastScene
	{
		const ShootingTest::FWorldFixture F{true};
		/** 150 and 450 cm away on the two sides. */
		AEnemyCharacter* Near = nullptr;
		AEnemyCharacter* Far = nullptr;

		FBlastScene()
		{
			EnemiesTest::SpawnFloor(F);
			Near = Spawn(FVector(150.0, 0.0, 0.0));
			Far = Spawn(FVector(-450.0, 0.0, 0.0));
			F.Tick(0.3f);
		}

		AEnemyCharacter* Spawn(const FVector& Location) const
		{
			AEnemyCharacter* Enemy = EnemiesTest::SpawnEnemy(F, Location);
			FPushableSettings& Settings = Enemy->GetPushable()->Settings;
			Settings.PushLimit = 10.f * Strength;
			Settings.StunThreshold = Strength;
			Settings.StunDuration = 1.f;
			return Enemy;
		}

		/** Not an enemy: takes pushes whole, like a player. */
		ACharacter* SpawnCharacter(const FVector& Location) const
		{
			ACharacter* Character = F.World->SpawnActor<ACharacter>(Location + FVector(0.0, 0.0, 100.0), FRotator::ZeroRotator);
			Character->SpawnDefaultController();
			USimpleDamageReceiverComponent* Receiver = NewObject<USimpleDamageReceiverComponent>(Character);
			Receiver->MaxDurability = 1000.f;
			Receiver->RegisterComponent();
			return Character;
		}

		float SpeedAfterTick(const ACharacter* Character, const FVector& Direction) const
		{
			F.Tick(1.f / 60.f);
			return Character->GetVelocity() | Direction;
		}
	};

	FShotExplosion MakeExplosion(const FHitPush& Push)
	{
		FShotExplosion Explosion;
		Explosion.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 1.f);
		Explosion.Radius = Radius;
		Explosion.Push = Push;
		Explosion.Behavior = TInstancedStruct<FExplosionBehavior>::Make<FRadialDamageExplosion>();
		return Explosion;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPushBlastTest, "TypicalShooter.Push.BlastFromTheCentre", ShootingTest::Flags)
bool FPushBlastTest::RunTest(const FString& Parameters)
{
	using namespace PushBlastTest;
	{
		const FBlastScene Scene;
		MakeExplosion(MakePush(2.f * Strength)).Explode(*Scene.F.World, Center);
		const float Near = Scene.SpeedAfterTick(Scene.Near, FVector::ForwardVector);
		const float Far = Scene.Far->GetVelocity() | FVector::BackwardVector;
		TestTrue(FString::Printf(TEXT("It pushes away from the centre (%.0f, %.0f)"), Near, Far), Near > 0.f && Far > 0.f);
		TestTrue(TEXT("... by the law of the damage: a quarter of the radius away three times as hard as at three quarters"), FMath::IsNearlyEqual(Near, 3.f * Far, 0.2f * Near));
		TestTrue(TEXT("It stuns near the centre"), Scene.Near->GetStagger()->IsStunned());
		TestFalse(TEXT("... and too weakly farther away"), Scene.Far->GetStagger()->IsStunned());
	}
	for (const bool bHurtsShooter : {false, true})
	{
		const FBlastScene Scene;
		ACharacter* Shooter = Scene.SpawnCharacter(FVector(0.0, 200.0, 0.0));
		Scene.F.Tick(0.3f);
		FShotExplosion Explosion = MakeExplosion(MakePush());
		Explosion.Damage.Instigator = Shooter;
		if (bHurtsShooter)
		{
			Explosion.Damage.Tags.AddTag(ShootingTags::Damage_Trait_HurtsShooter);
		}
		Explosion.Explode(*Scene.F.World, Center);
		TestEqual(TEXT("Who shot is pushed only by a blast that hurts them"), Scene.SpeedAfterTick(Shooter, FVector::RightVector) > 0.3f * Strength, bHurtsShooter);
	}
	{
		const FBlastScene Scene;
		ACharacter* Player = Scene.SpawnCharacter(FVector(0.0, 200.0, 0.0));
		Scene.F.Tick(0.3f);
		EnemyExplosion::Explode(*Scene.F.World, Center, Radius, 1.f, Scene.Near, 0.5f, MakePush());
		TestTrue(TEXT("An enemy's blast pushes a player"), Scene.SpeedAfterTick(Player, FVector::RightVector) > 0.3f * Strength);
		TestTrue(TEXT("... and other enemies"), (Scene.Far->GetVelocity() | FVector::BackwardVector) > 0.3f * Strength);
		TestTrue(TEXT("... but not its own"), Scene.Near->GetVelocity().IsNearlyZero(1.0));
	}
	{
		const FBlastScene Scene;
		ACharacter* Player = Scene.SpawnCharacter(FVector(0.0, 200.0, 0.0));
		Scene.F.Tick(0.3f);
		FNeoPlasmaBlast Blast;
		Blast.Radius = Radius;
		Blast.Damage = 1.f;
		Blast.Push = MakePush();
		Blast.Explode(*Scene.Near, Center, 1.f, Player);
		TestTrue(TEXT("NeoPlasma pushes who set it off too"), Scene.SpeedAfterTick(Player, FVector::RightVector) > 0.3f * Strength);
		TestTrue(TEXT("... and the enemies around"), (Scene.Far->GetVelocity() | FVector::BackwardVector) > 0.1f * Strength);
	}
	return true;
}

#endif
