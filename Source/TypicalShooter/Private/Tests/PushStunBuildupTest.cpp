// The stun built up (push and stun R7, R9): resistance, the fade, the threshold that stuns, the guard after a stun, and who is
// stunned by pushes of a steady rhythm. Pure meters.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Push/PushMeter.h"
#include "Push/PushRules.h"
#include "Push/StunMeter.h"

namespace PushStunBuildupTest
{
	/** Stunned for 3 s at 900. */
	FPushableSettings Settings(const float Resistance = 0.f)
	{
		FPushableSettings Out;
		Out.PushLimit = 350.f;
		Out.StunResistance = Resistance;
		Out.StunThreshold = 900.f;
		Out.StunDuration = 3.f;
		return Out;
	}

	/** Pushes last 0.5 s, a full buildup fades in 1 s, the guard lasts 2 s. */
	FPushRules Rules()
	{
		FPushRules Out;
		Out.PushDuration = 0.5f;
		Out.ExcessToStun = 1.f;
		Out.StunFadeTime = 1.f;
		Out.StunGuardTime = 2.f;
		return Out;
	}

	/** Which of the pushes of Strength, one every Interval seconds, stuns; 0 = none of twenty. */
	int32 StunnedByPush(const float Strength, const double Interval)
	{
		FPushMeter Push;
		FStunMeter Stun;
		for (int32 Count = 1; Count <= 20; ++Count)
		{
			const double Now = Count * Interval;
			if (Stun.Add(Push.Add(Strength, Now, Settings(), Rules()).ToStun, Now, Settings(), Rules()))
			{
				return Count;
			}
		}
		return 0;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPushStunBuildupTest, "TypicalShooter.Push.StunBuildup",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPushStunBuildupTest::RunTest(const FString& Parameters)
{
	using namespace PushStunBuildupTest;
	FStunMeter Meter;
	TestFalse(TEXT("Below the threshold: not stunned"), Meter.Add(600.f, 10.0, Settings(), Rules()));
	TestEqual(TEXT("All of it is built up"), Meter.GetBuildup(10.0), 600.f, 0.1f);
	TestEqual(TEXT("A full buildup fades in a second: half a second takes half of the threshold"), Meter.GetBuildup(10.5), 150.f, 0.1f);
	TestEqual(TEXT("... and never goes below nothing"), Meter.GetBuildup(12.0), 0.f);
	TestFalse(TEXT("The next one adds to what is left"), Meter.Add(600.f, 10.5, Settings(), Rules()));
	TestEqual(TEXT("... 150 + 600"), Meter.GetBuildup(10.5), 750.f, 0.1f);

	TestTrue(TEXT("The threshold reached: stunned"), Meter.Add(150.f, 10.5, Settings(), Rules()));
	TestTrue(TEXT("Stunned for the time of its type"), Meter.IsStunned(13.4));
	TestFalse(TEXT("... and no longer"), Meter.IsStunned(13.6));
	TestEqual(TEXT("The buildup is empty"), Meter.GetBuildup(10.5), 0.f);

	TestFalse(TEXT("Stunned: nothing builds up"), Meter.Add(5000.f, 12.0, Settings(), Rules()));
	TestEqual(TEXT("... at all"), Meter.GetBuildup(12.0), 0.f);
	TestFalse(TEXT("Stunned is not guarded yet"), Meter.IsGuarded(12.0));
	TestTrue(TEXT("Guarded after the stun"), Meter.IsGuarded(14.0));
	TestFalse(TEXT("Guarded: nothing builds up"), Meter.Add(5000.f, 14.0, Settings(), Rules()));
	TestFalse(TEXT("The guard is over"), Meter.IsGuarded(15.6));
	TestTrue(TEXT("... and it can be stunned again"), Meter.Add(900.f, 15.6, Settings(), Rules()));

	FPushRules NoGuard = Rules();
	NoGuard.StunGuardTime = 0.f;
	FStunMeter Unguarded;
	TestTrue(TEXT("Without a guard: stunned"), Unguarded.Add(900.f, 10.0, Settings(), NoGuard));
	TestFalse(TEXT("... nothing builds up during the stun all the same"), Unguarded.Add(900.f, 12.9, Settings(), NoGuard));
	TestFalse(TEXT("... no guard after it"), Unguarded.IsGuarded(13.0));
	TestTrue(TEXT("... and it can be stunned again at once"), Unguarded.Add(900.f, 13.0, Settings(), NoGuard));

	FStunMeter Resisting;
	TestFalse(TEXT("Resistance takes its share"), Resisting.Add(1000.f, 10.0, Settings(0.5f), Rules()));
	TestEqual(TEXT("... half of it"), Resisting.GetBuildup(10.0), 500.f, 0.1f);
	FStunMeter Immune;
	TestFalse(TEXT("Full resistance: never stunned"), Immune.Add(100000.f, 10.0, Settings(1.f), Rules()));
	TestFalse(TEXT("Without a threshold: never stunned"), FStunMeter().Add(100.f, 10.0, FPushableSettings(), Rules()));

	// The draft numbers of the design: a push of 900 against a limit of 350 and a threshold of 900.
	TestEqual(TEXT("A push a second never stuns"), StunnedByPush(900.f, 1.0), 0);
	TestEqual(TEXT("Two a second: the fifth does"), StunnedByPush(900.f, 0.5), 5);
	TestEqual(TEXT("One as strong as the limit and the threshold together does at once"), StunnedByPush(1250.f, 1.0), 1);
	TestEqual(TEXT("Weak frequent pushes only move"), StunnedByPush(100.f, 0.2), 0);
	return true;
}

#endif
