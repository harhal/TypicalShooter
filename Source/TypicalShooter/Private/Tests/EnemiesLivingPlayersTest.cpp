// Test that enemies go for living players only (BossCentaur R24): the body of a dead one stays in the level and is no target.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/EnemyDirectorSubsystem.h"
#include "Tests/EnemiesCentaurTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesLivingPlayersTest, "TypicalShooter.Enemies.Director.TargetsTheLiving", ShootingTest::Flags)
bool FEnemiesLivingPlayersTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const AEnemyCentaur* Enemy = CentaurTest::Spawn(F, false);
	const UEnemyDirectorSubsystem* Director = F.World->GetSubsystem<UEnemyDirectorSubsystem>();
	if (!TestNotNull(TEXT("An enemy"), Enemy) || !TestNotNull(TEXT("The director"), Director))
	{
		return false;
	}
	ACharacter* Near = CentaurTest::SpawnPlayer(F, FVector(800.0, 0.0, 0.0));
	ACharacter* Far = CentaurTest::SpawnPlayer(F, FVector(0.0, 1500.0, 0.0));
	TestTrue(TEXT("The nearest"), Director->FindTargetFor(Enemy) == Near);
	CentaurTest::Kill(*Near);
	TestTrue(TEXT("The nearest is dead: the other one"), Director->FindTargetFor(Enemy) == Far);
	CentaurTest::Kill(*Far);
	TestNull(TEXT("Nobody lives: no target"), Director->FindTargetFor(Enemy));
	return true;
}

#endif
