// Tests of the centaur's tanks as authored (BossCentaur R13-R15): a hit wounds the boss harder and uses the tank up, an empty one
// explodes once and takes its share of the full health, both together leave the boss some; the blast hurts who stands near, not the boss again.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/EnemyTankComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "Shooting/HealthComponent.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "Tests/EnemiesCentaurTestFixture.h"
#include "Tests/TestShooting.h"

namespace EnemiesCentaurTanksTest
{
	struct FScene
	{
		AEnemyCentaur* Boss = nullptr;
		UEnemyTankComponent* Left = nullptr;
		UEnemyTankComponent* Right = nullptr;
		float Full = 0.f;

		explicit FScene(const ShootingTest::FWorldFixture& F)
		{
			Boss = CentaurTest::Spawn(F, false);
			Left = Boss ? FindObjectFast<UEnemyTankComponent>(Boss, TEXT("TankLeft")) : nullptr;
			Right = Boss ? FindObjectFast<UEnemyTankComponent>(Boss, TEXT("TankRight")) : nullptr;
			F.Tick(0.2f);
			Full = Boss ? Boss->GetHealth()->GetMaxHealth() : 0.f;
		}

		bool IsReady(FAutomationTestBase& Test) const
		{
			return Test.TestNotNull(TEXT("The boss"), Boss) && Test.TestNotNull(TEXT("The left tank"), Left) && Test.TestNotNull(TEXT("The right tank"), Right);
		}

		float Lost() const { return Full - Boss->GetHealth()->GetHealth(); }

		/** A shot of Amount into Tank from its side of the boss. */
		void Shoot(const ShootingTest::FWorldFixture& F, const UEnemyTankComponent& Tank, const float Amount) const
		{
			const FVector Side = Boss->GetActorRightVector() * FMath::Sign(Tank.GetRelativeLocation().Y);
			FProjectileShotParams Params = TestShooting::ShotParams();
			Params.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Amount);
			Params.Speed = 5000.f;
			Params.DamageLossPerHit = 1.f;
			AShotProjectile::SpawnShot(F.World, ATestShotProjectile::StaticClass(), FTransform((-Side).Rotation(), Tank.GetComponentLocation() + Side * 600.0), Params);
			F.Tick(0.3f);
		}

		/** A hit on Tank itself, whatever its weak spot. */
		void HitTank(UEnemyTankComponent& Tank, const float Amount) const
		{
			FShotDamage Damage;
			Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Amount);
			IShotDamageReceiver::FindOnActor(Boss)->ReceiveShotDamage(Damage, FHitResult(Boss, &Tank, Tank.GetComponentLocation(), FVector::UpVector));
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurTankHitTest, "TypicalShooter.Enemies.Centaur.Tanks.HitWoundsTheBossAndTheTank", ShootingTest::Flags)
bool FEnemiesCentaurTankHitTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesCentaurTanksTest::FScene Scene(F);
	if (!Scene.IsReady(*this))
	{
		return false;
	}
	const float TankFull = Scene.Left->GetHealthLeft();
	TestEqual(TEXT("A weak spot per tank"), TInlineComponentArray<UEnemyWeakSpotComponent*>(Scene.Boss).Num(), 2);
	TestTrue(TEXT("The tank has health of its own"), TankFull > 0.f && TankFull < Scene.Full);
	Scene.Shoot(F, *Scene.Left, 10.f);
	TestTrue(FString::Printf(TEXT("More than the body would take (%.1f)"), Scene.Lost()), Scene.Lost() > 10.f);
	TestEqual(TEXT("The tank loses what the boss does"), TankFull - Scene.Left->GetHealthLeft(), Scene.Lost(), 0.01f);
	TestEqual(TEXT("The other tank is whole"), Scene.Right->GetHealthLeft(), TankFull);
	const float Before = Scene.Lost();
	EnemiesTest::Hit(Scene.Boss, 10.f);
	TestEqual(TEXT("A hit elsewhere wounds the boss"), Scene.Lost() - Before, 10.f, 0.01f);
	TestEqual(TEXT("... not the tank"), TankFull - Scene.Left->GetHealthLeft(), Before, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurTankExplodesTest, "TypicalShooter.Enemies.Centaur.Tanks.ExplodeOnceAndDoNotKill", ShootingTest::Flags)
bool FEnemiesCentaurTankExplodesTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesCentaurTanksTest::FScene Scene(F);
	if (!Scene.IsReady(*this))
	{
		return false;
	}
	const FVector Beside = Scene.Left->GetComponentLocation() - Scene.Boss->GetActorRightVector() * 250.0;
	const ACharacter* Player = CentaurTest::SpawnPlayer(F, FVector(Beside.X, Beside.Y, 0.0));
	USimpleDamageReceiverComponent* Receiver = NewObject<USimpleDamageReceiverComponent>(const_cast<ACharacter*>(Player));
	Receiver->MaxDurability = 1000.f;
	Receiver->RegisterComponent();
	F.Tick(0.2f);

	const float TankFull = Scene.Left->GetHealthLeft();
	Scene.HitTank(*Scene.Left, TankFull);
	F.Tick(0.1f);
	TestTrue(TEXT("The empty tank exploded"), Scene.Left->HasExploded() && !Scene.Right->HasExploded());
	TestEqual(TEXT("Its share of the full health besides the hit, no more"), Scene.Lost(), Scene.Full * Scene.Left->OwnerLossShare + TankFull, 0.5f);
	TestTrue(TEXT("Who stood near is hurt"), Receiver->GetDurability() < Receiver->MaxDurability);
	const float Durability = Receiver->GetDurability();
	const float Lost = Scene.Lost();
	Scene.HitTank(*Scene.Left, 1.f);
	TestEqual(TEXT("It does not explode again"), Receiver->GetDurability(), Durability);
	TestEqual(TEXT("... only the hit counts"), Scene.Lost(), Lost + 1.f, 0.1f);
	TestFalse(TEXT("The boss lives"), Scene.Boss->IsDead());

	Scene.HitTank(*Scene.Right, TankFull);
	TestTrue(TEXT("After the second one the boss still fights, worn down"), Scene.Right->HasExploded() && !Scene.Boss->IsDead() && Scene.Lost() > 0.5f * Scene.Full);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurTankGoneTest, "TypicalShooter.Enemies.Centaur.Tanks.NothingLeftToHit", ShootingTest::Flags)
bool FEnemiesCentaurTankGoneTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesCentaurTanksTest::FScene Scene(F);
	if (!Scene.IsReady(*this))
	{
		return false;
	}
	Scene.HitTank(*Scene.Left, Scene.Left->GetHealthLeft());
	F.Tick(0.1f);
	TestFalse(TEXT("The exploded tank is not seen"), Scene.Left->GetVisibleFlag());
	TestEqual(TEXT("... and takes no shots"), Scene.Left->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
	const float Before = Scene.Lost();
	Scene.Shoot(F, *Scene.Left, 10.f);
	// From the left, past where it was: the other tank.
	TestTrue(TEXT("A shot there goes on to the other tank"), Scene.Lost() > Before + 10.f && !Scene.Right->HasExploded());
	return true;
}

#endif
