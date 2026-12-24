// The fire rate comes from the attack stats alone: the frame a shot's timer happens to fire in must not slow it down.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/ShootingAbilityFixture.h"

namespace ShootingFireRateTest
{
	/** Projectiles of Seconds of held fire in bursts of Shots, Interval apart, the world stepping at Step. */
	inline int32 Fire(const float Shots, const float Interval, const float Seconds, const float Step)
	{
		const ShootingTest::FWorldFixture F(true);
		const ShootingAbilityTest::FShooter Shooter(F, EAttackSlot::Primary);
		Shooter.Setup(EAttackSlot::Primary, Shots, Interval, Interval, 1.f);
		Shooter.SetHeld(true);
		Shooter.Activate();
		F.Tick(Seconds, Step);
		return Shooter.Projectiles();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAttackFireRateTest, "TypicalShooter.Shooting.Ability.RateIndependentOfFrames", ShootingTest::Flags)
bool FAttackFireRateTest::RunTest(const FString& Parameters)
{
	// Shots every 0.13 s for 6 s: at 0, 0.13 ... 5.98 = 47, whatever the frame length.
	constexpr int32 Expected = 47;
	for (const float Step : {1.f / 30.f, 1.f / 60.f, 1.f / 144.f})
	{
		for (const float Shots : {1.f, 3.f})
		{
			const int32 Fired = ShootingFireRateTest::Fire(Shots, 0.13f, 6.f, Step);
			TestTrue(FString::Printf(TEXT("Bursts of %.0f at %.0f fps fire %d shots, expected %d"), Shots, 1.f / Step, Fired, Expected),
				FMath::Abs(Fired - Expected) <= 1);
		}
	}
	return true;
}

#endif
