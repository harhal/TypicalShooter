// Tests for the health text of labels and the HUD.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Shooting/HealthDisplay.h"
#include "Tests/ShootingTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesHealthTextTest, "TypicalShooter.Enemies.UI.HealthText", ShootingTest::Flags)
bool FEnemiesHealthTextTest::RunTest(const FString& Parameters)
{
	const FText Format = INVTEXT("Health: {0} / {1}");
	TestEqual(TEXT("Current / max, fractions rounded up"), HealthDisplay::FormatHealth(Format, 72.4f, 100.f).ToString(), FString(TEXT("Health: 73 / 100")));
	TestEqual(TEXT("No thousands separators"), HealthDisplay::FormatHealth(Format, 1000.f, 1500.f).ToString(), FString(TEXT("Health: 1000 / 1500")));
	return true;
}

#endif
