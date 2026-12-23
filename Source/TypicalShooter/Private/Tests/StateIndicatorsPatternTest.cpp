// Tests for the lamp pattern of a state indicator (StateIndicators R1-R3).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "StateIndicators/StateIndicatorSettings.h"
#include "ShootingTestFixture.h"
#include "StateIndicators/StateIndicatorPattern.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStateIndicatorsPatternTest, "TypicalShooter.StateIndicators.Pattern", ShootingTest::Flags)
bool FStateIndicatorsPatternTest::RunTest(const FString& Parameters)
{
	using L = EArenaLampState;
	using S = EStateIndicator;
	namespace P = StateIndicatorPattern;

	TestEqual(TEXT("Hidden: no lamps"), P::GetLamps(S::Hidden).Num(), 0);
	TestEqual(TEXT("Working: all on"), P::GetLamps(S::Working), TArray<L>{ L::On, L::On, L::On });
	TestEqual(TEXT("Fight: all blink"), P::GetLamps(S::Fight), TArray<L>{ L::Blinking, L::Blinking, L::Blinking });
	TestEqual(TEXT("NoPower: the middle one on"), P::GetLamps(S::NoPower), TArray<L>{ L::Off, L::On, L::Off });
	TestEqual(TEXT("Broken: the outer ones on"), P::GetLamps(S::Broken), TArray<L>{ L::On, L::Off, L::On });

	TestEqual(TEXT("Working colour"), P::GetColor(S::Working), EHudColor::Player);
	TestEqual(TEXT("Fight colour"), P::GetColor(S::Fight), EHudColor::Danger);
	TestEqual(TEXT("NoPower colour"), P::GetColor(S::NoPower), EHudColor::Interactive);
	TestEqual(TEXT("Broken colour"), P::GetColor(S::Broken), EHudColor::Hell);

	TestTrue(TEXT("Working lamp lit any time"), P::IsLit(S::Working, 0, 12.34f));
	TestTrue(TEXT("Fight lamp lit in the first half of a blink"), P::IsLit(S::Fight, 1, 0.1f));
	TestFalse(TEXT("Fight lamp dark in the second half"), P::IsLit(S::Fight, 1, 0.1f + 0.5f * GetDefault<UStateIndicatorSettings>()->FightInterval));
	TestFalse(TEXT("NoPower outer lamp dark"), P::IsLit(S::NoPower, 0, 1.f));
	TestTrue(TEXT("NoPower middle lamp lit"), P::IsLit(S::NoPower, 1, 1.f));
	TestTrue(TEXT("Broken outer lamp lit between glitches"), P::IsLit(S::Broken, 2, 1.f));
	TestFalse(TEXT("Broken middle lamp dark"), P::IsLit(S::Broken, 1, 1.f));
	TestFalse(TEXT("Broken lamp dark during a glitch"), P::IsLit(S::Broken, 0, GetDefault<UStateIndicatorSettings>()->GlitchPeriod + 0.5f * GetDefault<UStateIndicatorSettings>()->GlitchLength));
	TestFalse(TEXT("Out of range lamp dark"), P::IsLit(S::Working, 3, 0.f));

	TestFalse(TEXT("Working is steady"), P::IsAnimated(S::Working));
	TestFalse(TEXT("NoPower is steady"), P::IsAnimated(S::NoPower));
	TestFalse(TEXT("Hidden is steady"), P::IsAnimated(S::Hidden));
	TestTrue(TEXT("Fight blinks"), P::IsAnimated(S::Fight));
	TestTrue(TEXT("Broken glitches"), P::IsAnimated(S::Broken));
	return true;
}

#endif
