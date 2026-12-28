// Tests of the wave along the floor (BossCentaur R7): whom its front touches.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Types/EnemyShockwave.h"
#include "Tests/ShootingTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesShockwaveTouchesTest, "TypicalShooter.Enemies.Shockwave.Touches", ShootingTest::Flags)
bool FEnemiesShockwaveTouchesTest::RunTest(const FString& Parameters)
{
	// A front between 400 and 500 cm ahead, 45 degrees to each side, 40 high.
	const FEnemyShockwaveStep Step{FVector::ZeroVector, FVector::ForwardVector, 45.f, 400.f, 500.f, 20.f, 40.f};
	const float Radius = 34.f;
	TestTrue(TEXT("In front, on the floor"), EnemyShockwaves::Touches(Step, FVector(450.0, 0.0, 0.0), Radius));
	TestFalse(TEXT("Over it"), EnemyShockwaves::Touches(Step, FVector(450.0, 0.0, 41.0), Radius));
	TestFalse(TEXT("Not reached yet"), EnemyShockwaves::Touches(Step, FVector(540.0, 0.0, 0.0), Radius));
	TestFalse(TEXT("Passed already"), EnemyShockwaves::Touches(Step, FVector(340.0, 0.0, 0.0), Radius));
	TestTrue(TEXT("At the sector's edge"), EnemyShockwaves::Touches(Step, FRotator(0.0, 44.0, 0.0).Vector() * 450.0, Radius));
	TestTrue(TEXT("Half in the sector"), EnemyShockwaves::Touches(Step, FRotator(0.0, 47.0, 0.0).Vector() * 450.0, Radius));
	TestFalse(TEXT("Beside it"), EnemyShockwaves::Touches(Step, FRotator(0.0, 60.0, 0.0).Vector() * 450.0, Radius));
	TestFalse(TEXT("Behind"), EnemyShockwaves::Touches(Step, FVector(-450.0, 0.0, 0.0), Radius));
	return true;
}

#endif
