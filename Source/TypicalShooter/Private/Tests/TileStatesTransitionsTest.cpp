// Tests for the states of level objects (TileStates R1-R4, R11): what the conditions come to, unsupported states.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/States/TileState.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesTransitionsTest, "TypicalShooter.TileStates.Transitions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTileStatesTransitionsTest::RunTest(const FString& Parameters)
{
	using S = ETileState;
	const int32 All = TileStates::MakeStates({S::Broken, S::Sealed, S::AwaitingPower, S::Ready});
	auto Check = [this](const TCHAR* What, const FTileConditions& Conditions, const int32 States, const S Expected)
	{
		TestEqual(What, StaticEnum<S>()->GetNameStringByValue(static_cast<int64>(TileStates::Resolve(Conditions, States))),
			StaticEnum<S>()->GetNameStringByValue(static_cast<int64>(Expected)));
	};

	FTileConditions Object;
	Check(TEXT("no need for power"), Object, All, S::Ready);
	Object.bPowered = false;
	Check(TEXT("power lost"), Object, All, S::AwaitingPower);
	Object.bFight = true;
	Check(TEXT("a fight seals an unpowered object"), Object, All, S::Sealed);
	Object.bPowered = true;
	Check(TEXT("powered during the fight: still sealed"), Object, All, S::Sealed);
	Object.bFight = false;
	Check(TEXT("after the fight: by the power it has now"), Object, All, S::Ready);

	Object = {true, true, false};
	Check(TEXT("broken over everything"), Object, All, S::Broken);
	Object.bBroken = false;
	Check(TEXT("repaired: back to what lies under it"), Object, All, S::Sealed);

	const int32 NoSeal = TileStates::MakeStates({S::AwaitingPower});
	Check(TEXT("not sealed if it does not support it"), {false, true, true}, NoSeal, S::Ready);
	Check(TEXT("awaiting power shows through an unsupported seal"), {true, true, false}, NoSeal, S::AwaitingPower);
	Check(TEXT("nothing supported but Ready"), {true, true, false}, TileStates::MakeStates({}), S::Ready);
	TestTrue(TEXT("Ready is always supported"), TileStates::Supports(NoSeal, S::Ready));
	TestFalse(TEXT("Sealed is not"), TileStates::Supports(NoSeal, S::Sealed));

	for (const S State : {S::Broken, S::Sealed, S::AwaitingPower, S::Ready})
	{
		TestEqual(TEXT("only a ready object can be used"), TileStates::CanUse(State), State == S::Ready);
	}
	return true;
}

#endif
