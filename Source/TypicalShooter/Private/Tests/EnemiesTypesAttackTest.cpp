// Tests for the enemy type frame (enemy tactics, block C): the AI hands the decision to attack to the type
// (UpdateAttack with "may attack" = token, not hidden, not staggered) and tells it to drop the attack (StopAttack).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/EnemyAIController.h"
#include "Enemies/EnemyDirectorSubsystem.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemiesTypesTestEnemy.h"

namespace EnemiesTypesAttackTest
{
	AEnemiesTypesTestEnemy* SpawnTypeEnemy(const ShootingTest::FWorldFixture& F)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		return F.World->SpawnActor<AEnemiesTypesTestEnemy>(FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator, Params);
	}

	void SpawnPlayer(const ShootingTest::FWorldFixture& F, const FVector& Location)
	{
		APlayerController* Controller = F.World->SpawnActor<APlayerController>();
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Controller->Possess(F.World->SpawnActor<ACharacter>(Location + FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator, Params));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesAttackTokenTest, "TypicalShooter.Enemies.Types.AttackDecidedByType", ShootingTest::Flags)
bool FEnemiesTypesAttackTokenTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesAttackTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::AddNavigation(F);
	EnemiesTest::SpawnFloor(F);
	SpawnPlayer(F, FVector(1200.f, 0.f, 0.f));
	AEnemiesTypesTestEnemy* Enemy = SpawnTypeEnemy(F);
	F.Tick(0.2f);
	AEnemyAIController* Controller = Cast<AEnemyAIController>(Enemy->GetController());
	if (!TestNotNull(TEXT("AI controller"), Controller))
	{
		return false;
	}
	Controller->UpdateTarget();
	Enemy->Updates.Reset();
	Controller->UpdateFire();
	TestTrue(TEXT("The lone enemy holds the token"), Controller->HasAttackToken());
	TestTrue(TEXT("The type is asked, and may attack"), Enemy->Updates.Num() == 1 && Enemy->Updates[0]);
	TestFalse(TEXT("The type decides: it does not shoot"), Enemy->IsFiring());

	const int32 Stops = Enemy->Stops;
	Controller->StopCombat();
	TestEqual(TEXT("Leaving combat stops the type's attack"), Enemy->Stops, Stops + 1);
	Enemy->Updates.Reset();
	Controller->UpdateFire();
	TestTrue(TEXT("Without the token the type may not attack"), Enemy->Updates.Num() == 1 && !Enemy->Updates[0]);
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
	Enemy->UpdateAttack(Target, false);
	TestFalse(TEXT("May not: holds fire"), Enemy->IsFiring());
	Enemy->UpdateAttack(Target, true);
	TestTrue(TEXT("May and can: fires"), Enemy->IsFiring());
	Enemy->StopAttack();
	TestFalse(TEXT("Stop: releases"), Enemy->IsFiring());
	return true;
}

#endif
