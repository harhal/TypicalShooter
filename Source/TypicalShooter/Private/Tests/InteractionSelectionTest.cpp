// Tests for TInteractionSelection: follows the first candidate, manual steps clamp and pin, a pin survives re-sorting
// and is dropped when its candidate leaves the list.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Interaction/InteractionSelection.h"

namespace InteractionSelectionTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	int32 Selected(const TInteractionSelection<int32>& Selection)
	{
		const int32* Key = Selection.GetSelected();
		return Key ? *Key : -1;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInteractionSelectionFollowTest, "TypicalShooter.Interaction.Selection.FollowsFirst",
	InteractionSelectionTest::Flags)
bool FInteractionSelectionFollowTest::RunTest(const FString& Parameters)
{
	using namespace InteractionSelectionTest;
	TInteractionSelection<int32> Selection;
	TestEqual(TEXT("Empty: nothing selected"), Selection.GetSelectedIndex(), INDEX_NONE);
	TestNull(TEXT("Empty: no key"), Selection.GetSelected());

	Selection.SetCandidates({10, 20, 30});
	TestEqual(TEXT("First selected"), Selected(Selection), 10);
	TestFalse(TEXT("Not pinned"), Selection.IsPinned());

	Selection.SetCandidates({30, 10, 20});
	TestEqual(TEXT("Follows the new first"), Selected(Selection), 30);
	TestEqual(TEXT("Index 0"), Selection.GetSelectedIndex(), 0);

	Selection.SetCandidates({});
	TestEqual(TEXT("Emptied: nothing selected"), Selection.GetSelectedIndex(), INDEX_NONE);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInteractionSelectionStepTest, "TypicalShooter.Interaction.Selection.StepClamps",
	InteractionSelectionTest::Flags)
bool FInteractionSelectionStepTest::RunTest(const FString& Parameters)
{
	using namespace InteractionSelectionTest;
	TInteractionSelection<int32> Selection;
	Selection.Step(1);
	TestEqual(TEXT("Step on empty does nothing"), Selection.GetSelectedIndex(), INDEX_NONE);
	TestFalse(TEXT("Step on empty does not pin"), Selection.IsPinned());

	Selection.SetCandidates({10, 20, 30});
	Selection.Step(1);
	TestEqual(TEXT("Down one"), Selected(Selection), 20);
	TestTrue(TEXT("Manual step pins"), Selection.IsPinned());
	Selection.Step(5);
	TestEqual(TEXT("Clamped at the bottom"), Selected(Selection), 30);
	Selection.Step(-10);
	TestEqual(TEXT("Clamped at the top"), Selected(Selection), 10);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInteractionSelectionPinTest, "TypicalShooter.Interaction.Selection.Pin",
	InteractionSelectionTest::Flags)
bool FInteractionSelectionPinTest::RunTest(const FString& Parameters)
{
	using namespace InteractionSelectionTest;
	TInteractionSelection<int32> Selection;
	Selection.SetCandidates({10, 20, 30});
	Selection.Step(1);

	Selection.SetCandidates({30, 20, 10, 40});
	TestEqual(TEXT("Pinned candidate kept after re-sort"), Selected(Selection), 20);
	TestEqual(TEXT("At its new index"), Selection.GetSelectedIndex(), 1);

	Selection.SetCandidates({40, 30});
	TestEqual(TEXT("Pinned candidate left: back to first"), Selected(Selection), 40);
	TestFalse(TEXT("Pin dropped"), Selection.IsPinned());

	Selection.SetCandidates({20, 40, 30});
	TestEqual(TEXT("A returning candidate is not re-pinned"), Selected(Selection), 20);
	TestFalse(TEXT("Still not pinned"), Selection.IsPinned());
	return true;
}

#endif
