// Tests for the shooter's fire under the AI (enemy tactics, block C): it fires while it holds the token and can reach the
// target, and releases the trigger when the attack is stopped.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/EnemyAIController.h"
#include "Enemies/EnemyDirectorSubsystem.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Tests/EnemiesTestFixture.h"

namespace EnemiesTypesAttackTest
{
	void SpawnPlayer(const ShootingTest::FWorldFixture& F, const FVector& Location)
	{
		APlayerController* Controller = F.World->SpawnActor<APlayerController>();
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Controller->Possess(F.World->SpawnActor<ACharacter>(Location + FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator, Params));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesAttackTokenTest, "TypicalShooter.Enemies.Types.ShooterNeedsToken", ShootingTest::Flags)
bool FEnemiesTypesAttackTokenTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesAttackTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::AddNavigation(F);
	EnemiesTest::SpawnFloor(F);
	SpawnPlayer(F, FVector(1200.f, 0.f, 0.f));
	AEnemyCharacter* Enemy = EnemiesTest::SpawnEnemy(F);
	if (!Enemy->GetController())
	{
		Enemy->SpawnDefaultController();
	}
	F.Tick(0.2f);
	AEnemyAIController* Controller = Cast<AEnemyAIController>(Enemy->GetController());
	if (!TestNotNull(TEXT("AI controller"), Controller))
	{
		return false;
	}
	Controller->UpdateTarget();
	Controller->UpdateFire();
	TestTrue(TEXT("The lone enemy holds the token"), Controller->HasAttackToken());
	TestTrue(TEXT("It fires"), Enemy->IsFiring());
	Controller->StopCombat();
	TestFalse(TEXT("Leaving combat stops it"), Enemy->IsFiring());
	Controller->UpdateFire();
	TestFalse(TEXT("Without the token and a target it holds fire"), Enemy->IsFiring());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesAttackShooterTest, "TypicalShooter.Enemies.Types.ShooterFiresWhenItMay", ShootingTest::Flags)
bool FEnemiesTypesAttackShooterTest::RunTest(const FString& Parameters)
{
	// The default type (the shooter): fires while it may attack and can, releases on StopAttack.
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const ACharacter* Target = F.World->SpawnActor<ACharacter>(FVector(800.f, 0.f, 100.f), FRotator::ZeroRotator, Params);
	AEnemyCharacter* Enemy = EnemiesTest::SpawnEnemy(F);
	Enemy->UpdateFiring(nullptr);
	TestFalse(TEXT("May not: holds fire"), Enemy->IsFiring());
	Enemy->UpdateFiring(Target);
	TestTrue(TEXT("May and can: fires"), Enemy->IsFiring());
	Enemy->StopAttack();
	TestFalse(TEXT("Stop: releases"), Enemy->IsFiring());
	return true;
}

#endif
