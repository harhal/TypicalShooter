// When the shots of a burst are due. Pure time, no world.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Shooting/BurstSchedule.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShootingBurstScheduleTest, "TypicalShooter.Shooting.BurstSchedule",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FShootingBurstScheduleTest::RunTest(const FString& Parameters)
{
	int32 Shots = 0;
	const auto Fire = [&Shots] { ++Shots; return true; };
	FBurstSchedule Burst;
	Burst.Begin(10.0);
	Burst.StartBurst(3);
	TestEqual(TEXT("The next shot is an interval away"), Burst.FireDue(10.0, 0.f, 0.25f, 1.f, Fire).Get(-1.f), 0.25f);
	TestEqual(TEXT("The first one is fired at once"), Shots, 1);
	TestEqual(TEXT("A late frame does not move the shots after it"), Burst.FireDue(10.375, 0.125f, 0.25f, 1.f, Fire).Get(-1.f), 0.125f);
	TestFalse(TEXT("The burst goes on"), Burst.IsBurstOver());
	TestEqual(TEXT("After the last shot the next burst is waited for"), Burst.FireDue(10.5, 0.f, 0.25f, 1.f, Fire).Get(-1.f), 1.f);
	TestTrue(TEXT("The burst is over"), Burst.IsBurstOver() && Shots == 3);

	Shots = 0;
	Burst.Begin(0.0);
	Burst.StartBurst(100);
	Burst.FireDue(50.0, 0.5f, 0.25f, 1.f, Fire);
	TestEqual(TEXT("A hitch gives no volley: one frame of lateness at most"), Shots, 3);

	Shots = 0;
	Burst.StartBurst(5);
	Burst.FireDue(60.0, 0.f, 0.f, 1.f, Fire);
	TestEqual(TEXT("Without an interval the whole burst goes at once"), Shots, 5);

	Burst.StartBurst(5);
	TestFalse(TEXT("A shot that can't be fired ends the attack"), Burst.FireDue(70.0, 0.f, 0.f, 1.f, [] { return false; }).IsSet());
	return true;
}

#endif
