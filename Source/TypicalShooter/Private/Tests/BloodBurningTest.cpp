// Fire closes its own wounds (BloodAndLeech R2): burning takes health away and spills no blood.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/SphereComponent.h"
#include "Enemies/Types/EnemyHazardZone.h"
#include "NeoPlasma/PlasmedEffect.h"
#include "Tests/BloodTestFixture.h"
#include "Tests/NeoPlasmaTestFixture.h"

namespace BloodBurningTest
{
	/** The project's status "plasmed", from the pool of its core; null without one. */
	TSubclassOf<UPlasmedEffect> LoadStatus()
	{
		const TSubclassOf<ANeoPlasmaCore> Core = NeoPlasmaTest::LoadCoreClass();
		const AEnemyPlasmaPool* Pool = Core ? Cast<AEnemyPlasmaPool>(Core.GetDefaultObject()->Blast.PoolClass.GetDefaultObject()) : nullptr;
		return Pool ? Pool->Status : nullptr;
	}

	void Burn(const BloodTest::FBleeding& B, const float Amount)
	{
		FShotDamage Damage;
		Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Amount);
		Damage.Tags.AddTag(ShootingTags::Damage_Trait_Burning);
		IShotDamageReceiver::FindOnActor(B.Wounded)->ReceiveShotDamage(Damage, FHitResult());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBloodBurningTest, "TypicalShooter.Blood.Puddles.BurningSpillsNothing", ShootingTest::Flags)
bool FBloodBurningTest::RunTest(const FString& Parameters)
{
	const BloodTest::FBleeding B;
	BloodBurningTest::Burn(B, 100.f);
	TestEqual(TEXT("The health is gone"), B.Health->GetHealth(), 900.f);
	TestEqual(TEXT("No blood on the floor"), B.Portions().Num(), 0);
	B.Hurt(10.f);
	TestEqual(TEXT("The next wound bleeds only for itself"), B.Total(), 0.4f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBloodBurningPlasmaTest, "TypicalShooter.Blood.Puddles.PlasmaSpillsNothing", ShootingTest::Flags)
bool FBloodBurningPlasmaTest::RunTest(const FString& Parameters)
{
	const TSubclassOf<UPlasmedEffect> Status = BloodBurningTest::LoadStatus();
	if (!TestNotNull(TEXT("The status \"plasmed\""), Status.Get()))
	{
		return false;
	}
	const BloodTest::FBleeding B;
	UPlasmedEffect::Give(*B.Wounded, Status, nullptr);
	B.F.Tick(Status.GetDefaultObject()->GetDuration());
	TestTrue(TEXT("It burns enough for a puddle"), 1000.f - B.Health->GetHealth() >= B.Scope.Rules->SmallestSpill * B.Scope.Rules->Prices.Wound);
	TestEqual(TEXT("No blood on the floor"), B.Portions().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBloodBurningZoneTest, "TypicalShooter.Blood.Puddles.FireSpillsNothing", ShootingTest::Flags)
bool FBloodBurningZoneTest::RunTest(const FString& Parameters)
{
	const BloodTest::FBleeding B;
	USphereComponent* Shape = NewObject<USphereComponent>(B.Wounded); // the fire finds whom it burns by collision
	Shape->InitSphereRadius(40.f);
	Shape->SetCollisionProfileName(TEXT("Pawn"));
	Shape->SetupAttachment(B.Wounded->GetRootComponent());
	Shape->RegisterComponent();
	AEnemyHazardZone* Zone = B.F.World->SpawnActor<AEnemyHazardZone>();
	Zone->DamageInterval = 0.25f;
	Zone->ReachHeight = 200.f;
	Zone->Arm(200.f, 0.f, 2.f, 20.f, nullptr);
	B.F.Tick(1.5f);
	TestTrue(TEXT("The fire hurts"), B.Health->GetHealth() <= 980.f);
	TestEqual(TEXT("No blood on the floor"), B.Portions().Num(), 0);
	return true;
}

#endif
