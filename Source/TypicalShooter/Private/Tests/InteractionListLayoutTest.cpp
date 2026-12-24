// Tests for InteractionListLayout: the selected item stays in its slot, neighbours shift around it, slots past the ends
// of the list are empty, edge slots are translucent.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Interaction/InteractionListLayout.h"

namespace InteractionListLayoutTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** 5 slots, selected in slot 2, edges 0.4. */
	InteractionListLayout::FParams FiveSlots()
	{
		InteractionListLayout::FParams Params;
		Params.VisibleSlots = 5;
		Params.SelectedSlot = 2;
		Params.EdgeSlotOpacity = 0.4f;
		return Params;
	}

	TArray<int32> Items(const TArray<InteractionListLayout::FSlot>& Slots)
	{
		TArray<int32> Result;
		for (const InteractionListLayout::FSlot& Slot : Slots)
		{
			Result.Add(Slot.ItemIndex);
		}
		return Result;
	}

	TArray<float> Opacities(const TArray<InteractionListLayout::FSlot>& Slots)
	{
		TArray<float> Result;
		for (const InteractionListLayout::FSlot& Slot : Slots)
		{
			Result.Add(Slot.IsEmpty() ? 0.f : Slot.Opacity);
		}
		return Result;
	}

	int32 SelectedSlot(const TArray<InteractionListLayout::FSlot>& Slots)
	{
		return Slots.IndexOfByPredicate([](const InteractionListLayout::FSlot& Slot) { return Slot.bSelected; });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInteractionListLayoutShiftTest, "TypicalShooter.Interaction.ListLayout.Shift",
	InteractionListLayoutTest::Flags)
bool FInteractionListLayoutShiftTest::RunTest(const FString& Parameters)
{
	using namespace InteractionListLayoutTest;
	const InteractionListLayout::FParams Params = FiveSlots();

	const TArray<InteractionListLayout::FSlot> Middle = InteractionListLayout::Build(Params, 10, 5);
	TestEqual(TEXT("Neighbours around the selected item"), Items(Middle), TArray<int32>{3, 4, 5, 6, 7});
	TestEqual(TEXT("Selected item in the fixed slot"), SelectedSlot(Middle), 2);
	TestEqual(TEXT("Edge slots translucent"), Opacities(Middle), TArray<float>{0.4f, 1.f, 1.f, 1.f, 0.4f});

	const TArray<InteractionListLayout::FSlot> Next = InteractionListLayout::Build(Params, 10, 6);
	TestEqual(TEXT("Stepping shifts the rows"), Items(Next), TArray<int32>{4, 5, 6, 7, 8});
	TestEqual(TEXT("Selection stays in its slot"), SelectedSlot(Next), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInteractionListLayoutEndsTest, "TypicalShooter.Interaction.ListLayout.Ends",
	InteractionListLayoutTest::Flags)
bool FInteractionListLayoutEndsTest::RunTest(const FString& Parameters)
{
	using namespace InteractionListLayoutTest;
	const InteractionListLayout::FParams Params = FiveSlots();
	constexpr int32 None = INDEX_NONE;

	const TArray<InteractionListLayout::FSlot> Top = InteractionListLayout::Build(Params, 10, 0);
	TestEqual(TEXT("Nothing above the first item"), Items(Top), TArray<int32>{None, None, 0, 1, 2});
	TestEqual(TEXT("Only the bottom edge is translucent"), Opacities(Top), TArray<float>{0.f, 0.f, 1.f, 1.f, 0.4f});

	// The list ends before the bottom edge slot: no translucent row on that side.
	const TArray<InteractionListLayout::FSlot> Short = InteractionListLayout::Build(Params, 3, 1);
	TestEqual(TEXT("Short list"), Items(Short), TArray<int32>{None, 0, 1, 2, None});
	TestEqual(TEXT("Short list: no translucent rows"), Opacities(Short), TArray<float>{0.f, 1.f, 1.f, 1.f, 0.f});

	const TArray<InteractionListLayout::FSlot> Empty = InteractionListLayout::Build(Params, 0, INDEX_NONE);
	TestEqual(TEXT("Empty list: all slots empty"), Items(Empty), TArray<int32>{None, None, None, None, None});
	TestEqual(TEXT("Empty list: nothing selected"), SelectedSlot(Empty), (int32)INDEX_NONE);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInteractionListLayoutParamsTest, "TypicalShooter.Interaction.ListLayout.Params",
	InteractionListLayoutTest::Flags)
bool FInteractionListLayoutParamsTest::RunTest(const FString& Parameters)
{
	using namespace InteractionListLayoutTest;
	InteractionListLayout::FParams Params = FiveSlots();
	Params.VisibleSlots = 3;
	Params.SelectedSlot = 0;
	Params.EdgeSlotOpacity = 0.5f;

	const TArray<InteractionListLayout::FSlot> Slots = InteractionListLayout::Build(Params, 5, 1);
	TestEqual(TEXT("Selected at the top slot"), Items(Slots), TArray<int32>{1, 2, 3});
	TestEqual(TEXT("A selected edge slot is not faded"), Opacities(Slots), TArray<float>{1.f, 1.f, 0.5f});

	Params.SelectedSlot = 7;
	TestEqual(TEXT("Selected slot clamped to the slots"), SelectedSlot(InteractionListLayout::Build(Params, 5, 1)), 2);
	return true;
}

#endif
