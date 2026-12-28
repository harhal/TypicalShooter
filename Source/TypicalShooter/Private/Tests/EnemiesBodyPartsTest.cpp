// Tests of an enemy's body parts (BossCentaur R5, R13): shots hit the part in their way, a weak spot on a part only with that part, a
// shield stops shots.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/EnemyBodyPartComponent.h"
#include "Enemies/EnemyHitBodies.h"
#include "EngineUtils.h"
#include "Tests/EnemiesWeakSpotsTestFixture.h"

namespace EnemiesBodyPartsTest
{
	/** The weak spots' scene, the enemy with a chest towards the shooter and a tank with a weak spot behind it. */
	struct FScene : EnemiesWeakSpotsTest::FScene
	{
		UEnemyBodyPartComponent* Chest = nullptr;
		UEnemyBodyPartComponent* Tank = nullptr;
		UEnemyWeakSpotComponent* Spot = nullptr;

		explicit FScene(const ShootingTest::FWorldFixture& F) : EnemiesWeakSpotsTest::FScene(F)
		{
			Chest = AddPart(FVector(30.0, 0.0, 0.0));
			Tank = AddPart(FVector(-60.0, 0.0, 0.0));
			Spot = AddCore(0.f, 30.f);
			Spot->AttachToComponent(Tank, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
			EnemyHitBodies::Apply(*Enemy);
		}

		UEnemyBodyPartComponent* AddPart(const FVector& Location) const
		{
			UEnemyBodyPartComponent* Part = NewObject<UEnemyBodyPartComponent>(Enemy);
			Part->SetBoxExtent(FVector(10.0, 30.0, 30.0));
			Part->SetupAttachment(Enemy->GetRootComponent());
			Part->SetRelativeLocation(Location);
			Part->RegisterComponent();
			return Part;
		}

		/** The enemy turns its back to the shots. */
		void TurnAround(const ShootingTest::FWorldFixture& F) const
		{
			Enemy->SetActorRotation(FRotator::ZeroRotator);
			F.Tick(0.05f);
		}
	};

	int32 CountShots(const UWorld& World)
	{
		int32 Count = 0;
		for (TActorIterator<AShotProjectile> It(&World); It; ++It)
		{
			++Count;
		}
		return Count;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesBodyPartsSpotTest, "TypicalShooter.Enemies.BodyParts.SpotOnlyWithItsPart", ShootingTest::Flags)
bool FEnemiesBodyPartsSpotTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesBodyPartsTest::FScene Scene(F);
	Scene.Fire(F, 0.f);
	TestEqual(TEXT("The chest in the way of the tank: the body's damage"), Scene.Lost(), 10.f);
	Scene.TurnAround(F);
	Scene.Fire(F, 0.f);
	TestEqual(TEXT("From behind the tank is hit: its multiplier"), Scene.Lost(), 10.f + 10.f * Scene.Spot->GetMultiplier(), 0.01f);
	Scene.Fire(F, 60.f);
	TestEqual(TEXT("Past the parts, through the capsule: a miss"), Scene.Lost(), 10.f + 10.f * Scene.Spot->GetMultiplier(), 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesBodyPartsShieldTest, "TypicalShooter.Enemies.BodyParts.ShieldStopsShots", ShootingTest::Flags)
bool FEnemiesBodyPartsShieldTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesBodyPartsTest::FScene Scene(F);
	Scene.Chest->bShield = true;
	Scene.Fire(F, 0.f);
	TestEqual(TEXT("No damage"), Scene.Lost(), 0.f);
	Scene.Fire(F, 0.f, 0.f);
	TestEqual(TEXT("Nor by a shot that pierces everything"), Scene.Lost(), 0.f);
	TestEqual(TEXT("The shots are gone"), EnemiesBodyPartsTest::CountShots(*F.World), 0);
	Scene.Chest->bShield = false;
	Scene.Fire(F, 0.f);
	TestEqual(TEXT("No longer a shield: damage"), Scene.Lost(), 10.f);
	return true;
}

#endif
