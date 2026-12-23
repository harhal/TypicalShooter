// Enemy orientation (Docs/Features/Locomotion.md, R14, iteration 5): without a target an enemy turns towards its
// movement; with a target it turns smoothly to face it and strafes (unless its class says otherwise).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/EnemyAIController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/TestEnemies.h"

namespace LocomotionEnemyTest
{
	/** Enemy at the origin facing +X, player character at (0, 1200): 90 degrees to the enemy's right. */
	struct FScene
	{
		AEnemyCharacter* Enemy = nullptr;
		AEnemyAIController* Controller = nullptr;
		ACharacter* Player = nullptr;

		explicit FScene(const ShootingTest::FWorldFixture& F)
		{
			EnemiesTest::AddNavigation(F);
			EnemiesTest::SpawnFloor(F);
			Enemy = EnemiesTest::SpawnEnemy(F);
			Controller = Cast<AEnemyAIController>(Enemy->GetController());

			APlayerController* PlayerController = F.World->SpawnActor<APlayerController>();
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Player = F.World->SpawnActor<ACharacter>(FVector(0.f, 1200.f, 100.f), FRotator::ZeroRotator, Params);
			PlayerController->Possess(Player);
			F.Tick(0.2f);
		}

		bool IsStrafing() const
		{
			const UCharacterMovementComponent* Movement = Enemy->GetCharacterMovement();
			return Movement->bUseControllerDesiredRotation && !Movement->bOrientRotationToMovement && !Enemy->bUseControllerRotationYaw;
		}

		bool IsOrientingToMovement() const
		{
			const UCharacterMovementComponent* Movement = Enemy->GetCharacterMovement();
			return Movement->bOrientRotationToMovement && !Movement->bUseControllerDesiredRotation && !Enemy->bUseControllerRotationYaw;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionEnemyOrientationTest, "TypicalShooter.Locomotion.Enemy.Orientation", ShootingTest::Flags)
bool FLocomotionEnemyOrientationTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const LocomotionEnemyTest::FScene S(F);
	if (!TestNotNull(TEXT("AI controller"), S.Controller))
	{
		return false;
	}
	S.Controller->ClearFocus(EAIFocusPriority::Gameplay);
	S.Enemy->SetHasTarget(false);
	TestEqual(TEXT("No target: turns to movement"), S.Enemy->GetOrientationMode(), EEnemyOrientationMode::OrientToMovement);
	TestTrue(TEXT("Movement flags of orient-to-movement"), S.IsOrientingToMovement());

	S.Controller->UpdateTarget();
	TestEqual(TEXT("With a target: strafes"), S.Enemy->GetOrientationMode(), EEnemyOrientationMode::Strafe);
	TestTrue(TEXT("Movement flags of strafing"), S.IsStrafing());

	F.Tick(0.05f);
	const float EarlyYaw = static_cast<float>(S.Enemy->GetActorRotation().Yaw);
	TestTrue(FString::Printf(TEXT("Turns smoothly, no snap (yaw %.0f after 0.05 s)"), EarlyYaw), EarlyYaw > 1.f && EarlyYaw < 80.f);
	F.Tick(1.f);
	TestEqual(TEXT("Faces the target"), static_cast<float>(S.Enemy->GetActorRotation().Yaw), 90.f, 3.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionEnemyCombatOrientationTest, "TypicalShooter.Locomotion.Enemy.CombatOrientationPerClass", ShootingTest::Flags)
bool FLocomotionEnemyCombatOrientationTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Shooters strafe in combat by default"), GetDefault<ATestEnemy>()->CombatOrientation, EEnemyOrientationMode::Strafe);

	const ShootingTest::FWorldFixture F(true);
	const LocomotionEnemyTest::FScene S(F);
	S.Enemy->CombatOrientation = EEnemyOrientationMode::OrientToMovement;
	S.Enemy->SetHasTarget(true);
	TestEqual(TEXT("A class may keep turning to movement in combat"), S.Enemy->GetOrientationMode(), EEnemyOrientationMode::OrientToMovement);
	return true;
}

#endif
