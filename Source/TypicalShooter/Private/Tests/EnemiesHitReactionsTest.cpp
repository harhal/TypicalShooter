// Tests for what every enemy tells of the hits it takes (Docs/Features/EnemyHitReactions.md R3, R10): one body component,
// whatever the type, that knows where the shot flew.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Enemies/Types/EnemyBodyHitsComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyBodyStateListener.h"
#include "Tests/EnemyBodyStateScenarios.h"
#include "Tests/EnemyTypesTestContent.h"
#include "UObject/StrongObjectPtr.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesHitReactionsEveryTypeTest, "TypicalShooter.Enemies.HitReactions.EveryTypeTells", ShootingTest::Flags)
bool FEnemiesHitReactionsEveryTypeTest::RunTest(const FString& Parameters)
{
	TArray<UClass*> Classes = {LoadClass<AEnemyCharacter>(nullptr, EnemyTypesTestContent::ShooterPath)};
	TArray<const TCHAR*> Names = EnemyTypesTestContent::GetTypeNames();
	Names.Append({EnemyTypesTestContent::Enforcer, EnemyTypesTestContent::ImpSecurity});
	for (const TCHAR* Name : Names)
	{
		Classes.Add(EnemyTypesTestContent::LoadTypeClass(Name));
	}
	for (UClass* Class : Classes)
	{
		if (!TestNotNull(TEXT("The enemy's blueprint"), Class))
		{
			continue;
		}
		const ShootingTest::FWorldFixture F(true);
		const FTransform Transform(FVector(0.0, 0.0, 100.0));
		AEnemyCharacter* Enemy = F.World->SpawnActorDeferred<AEnemyCharacter>(Class, Transform);
		Enemy->AutoPossessAI = EAutoPossessAI::Disabled;
		Enemy->FinishSpawning(Transform);
		TInlineComponentArray<UEnemyBodyHitsComponent*> Bodies(Enemy);
		if (!TestEqual(Class->GetName() + TEXT(" has one body that tells hits"), Bodies.Num(), 1))
		{
			continue;
		}
		TestTrue(Class->GetName() + TEXT(": the base class knows it"), Enemy->GetBodyHits() == Bodies[0]);
		const TStrongObjectPtr<UEnemyBodyStateListener> Told(NewObject<UEnemyBodyStateListener>());
		Told->ListenHits(*Bodies[0]);
		F.Tick(0.1f);
		EnemiesTest::Shoot(*Enemy, FVector::BackwardVector, 1.f);
		TestTrue(Class->GetName() + TEXT(" tells a shot from the front once"),
			Told->Hits.Num() == 1 && Told->Hits[0].Equals(FVector::BackwardVector, 0.01));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesHitReactionsReplicatesTest, "TypicalShooter.Enemies.HitReactions.Replicates",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FEnemiesHitReactionsReplicatesTest::RunTest(const FString& Parameters)
{
	return EnemyBodyStateScenarios::TestHitsReplicate(*this, EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Enforcer));
}

#endif
