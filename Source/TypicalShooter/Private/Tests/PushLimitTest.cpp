// How much of a push is accepted (push and stun R1, R2, R4): resistance, the limit shared by the pushes still going, their
// fading, and the excess that turns into stun. Pure meter.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Push/PushMeter.h"
#include "Push/PushRules.h"

namespace PushLimitTest
{
	FPushableSettings Settings(const float Resistance, const float Limit)
	{
		FPushableSettings Out;
		Out.PushResistance = Resistance;
		Out.PushLimit = Limit;
		return Out;
	}

	/** Pushes last half a second, the excess turns into stun one to one. */
	FPushRules Rules()
	{
		FPushRules Out;
		Out.PushDuration = 0.5f;
		Out.ExcessToStun = 1.f;
		return Out;
	}

	struct FCase
	{
		const TCHAR* What;
		float Strength;
		float Resistance;
		float Limit;
		float Accepted;
		float ToStun;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPushLimitTest, "TypicalShooter.Push.Limit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPushLimitTest::RunTest(const FString& Parameters)
{
	using namespace PushLimitTest;
	const FCase Cases[] = {
		{TEXT("Below the limit: all of it"), 300.f, 0.f, 500.f, 300.f, 0.f},
		{TEXT("Over the limit: the excess turns into stun"), 900.f, 0.f, 500.f, 500.f, 400.f},
		{TEXT("Resistance comes before the limit"), 900.f, 0.5f, 400.f, 400.f, 50.f},
		{TEXT("What resistance takes disappears"), 900.f, 0.5f, 500.f, 450.f, 0.f},
		{TEXT("Full resistance: neither push nor stun"), 1600.f, 1.f, 0.f, 0.f, 0.f},
		{TEXT("No push"), 0.f, 0.f, 500.f, 0.f, 0.f},
	};
	for (const FCase& Case : Cases)
	{
		FPushMeter Meter;
		const FPushAnswer Answer = Meter.Add(Case.Strength, 10.0, Settings(Case.Resistance, Case.Limit), Rules());
		TestEqual(FString::Printf(TEXT("%s: accepted"), Case.What), Answer.Accepted, Case.Accepted, 0.1f);
		TestEqual(FString::Printf(TEXT("%s: to stun"), Case.What), Answer.ToStun, Case.ToStun, 0.1f);
	}

	const FPushableSettings Type = Settings(0.f, 500.f);
	FPushMeter Meter;
	Meter.Add(400.f, 10.0, Type, Rules());
	TestEqual(TEXT("Halfway a push has half of its speed"), Meter.GetSpeed(10.25), 200.f, 0.1f);
	const FPushAnswer Second = Meter.Add(400.f, 10.25, Type, Rules());
	TestEqual(TEXT("A push still going occupies the limit with its current speed"), Second.Accepted, 300.f, 0.1f);
	TestEqual(TEXT("... the excess turns into stun"), Second.ToStun, 100.f, 0.1f);
	TestEqual(TEXT("Together they never exceed the limit"), Meter.GetSpeed(10.25), 500.f, 0.1f);
	TestEqual(TEXT("The first is over, the second fades on"), Meter.GetSpeed(10.5), 150.f, 0.1f);
	TestEqual(TEXT("All over: the limit is free again"), Meter.Add(500.f, 10.75, Type, Rules()).Accepted, 500.f, 0.1f);

	FPushRules Half = Rules();
	Half.ExcessToStun = 0.5f;
	TestEqual(TEXT("The project's share of the excess turns into stun"), FPushMeter().Add(900.f, 10.0, Type, Half).ToStun, 200.f, 0.1f);
	return true;
}

#endif
