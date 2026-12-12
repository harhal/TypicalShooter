// The slot plan of an arena's puzzle triggers (PuzzleSlots R7, R8): free slots of the kind, spread over cells, decor
// swapped for decor with slots when short, stable for a seed.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Rooms/Puzzles/PuzzleSlotPlan.h"
#include "LevelGen/Tiles/LevelTriggerSlotComponent.h"

namespace PuzzleSlotsPlanTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	FLevelCell Cell(const int32 Q)
	{
		FLevelCell Result;
		Result.Hex = FHhAxialCoord(Q, 0);
		return Result;
	}

	FLevelTileTriggerSlot Slot(const std::initializer_list<EArenaTriggerKind> Kinds, const FVector& At = FVector(-50.0, 0.0, 100.0))
	{
		return {FTransform(At), ULevelTriggerSlotComponent::MakeKinds(Kinds)};
	}

	FPuzzleSlotCarrier Carrier(const int32 Q, const TArray<FLevelTileTriggerSlot>& Slots, const bool bDecor)
	{
		FPuzzleSlotCarrier Result;
		Result.Transform = FTransform(FVector(1000.0 * Q, 0.0, 0.0));
		Result.Slots = Slots;
		Result.Cell = Cell(Q);
		Result.bDecor = bDecor;
		return Result;
	}

	int32 CountPicks(const FPuzzleSlotPlan& Plan)
	{
		int32 Count = 0;
		for (const TArray<FPuzzleSlotPick>& Picks : Plan.Triggers)
		{
			Count += Picks.Num();
		}
		return Count;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuzzleSlotsPlanAssignTest, "TypicalShooter.PuzzleSlots.Plan.Assign", PuzzleSlotsPlanTest::Flags)
bool FPuzzleSlotsPlanAssignTest::RunTest(const FString& Parameters)
{
	using namespace PuzzleSlotsPlanTest;
	// Cell 0: a pillar with two button slots; cell 1: decor with a button + target slot; cell 2: a niche with a target slot.
	const TArray<FPuzzleSlotCarrier> Carriers = {
		Carrier(0, {Slot({EArenaTriggerKind::Button}), Slot({EArenaTriggerKind::Button}, FVector(50.0, 0.0, 100.0))}, false),
		Carrier(1, {Slot({EArenaTriggerKind::Button, EArenaTriggerKind::Target})}, true),
		Carrier(2, {Slot({EArenaTriggerKind::Target})}, false)};
	FRandomStream Random(3);
	const FPuzzleSlotPlan Plan = PuzzleSlotPlanner::Plan(Carriers, {}, {{EArenaTriggerKind::Button, 2}, {EArenaTriggerKind::Target, 2}}, Random);
	if (!TestEqual(TEXT("A pick list per need"), Plan.Triggers.Num(), 2))
	{
		return false;
	}
	TestEqual(TEXT("Two buttons"), Plan.Triggers[0].Num(), 2);
	TSet<int32> ButtonCarriers;
	for (const FPuzzleSlotPick& Pick : Plan.Triggers[0])
	{
		ButtonCarriers.Add(Pick.Carrier);
	}
	TestEqual(TEXT("... spread over two cells"), ButtonCarriers.Num(), 2);
	TestEqual(TEXT("Targets get what is left: one slot"), Plan.Triggers[1].Num(), 1);
	TestEqual(TEXT("... the niche's, the decor's is taken"), Plan.Triggers[1].IsEmpty() ? INDEX_NONE : Plan.Triggers[1][0].Carrier, 2);
	const FPuzzleSlotPick* OnNiche = Plan.Triggers[1].IsEmpty() ? nullptr : &Plan.Triggers[1][0];
	TestTrue(TEXT("A pick stands at the slot in the world"),
		OnNiche && OnNiche->Transform.GetLocation().Equals(FVector(2000.0 - 50.0, 0.0, 100.0), 0.01));
	TestTrue(TEXT("No options, nothing swapped"), Plan.Swapped.IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuzzleSlotsPlanSupplyTest, "TypicalShooter.PuzzleSlots.Plan.Supply", PuzzleSlotsPlanTest::Flags)
bool FPuzzleSlotsPlanSupplyTest::RunTest(const FString& Parameters)
{
	using namespace PuzzleSlotsPlanTest;
	// One destructible slot on a pillar; four plain decor; a pillar without slots.
	TArray<FPuzzleSlotCarrier> Carriers = {Carrier(0, {Slot({EArenaTriggerKind::Destructible})}, false), Carrier(5, {}, false)};
	for (int32 Q = 1; Q <= 4; ++Q)
	{
		Carriers.Add(Carrier(Q, {}, true));
	}
	const TArray<FPuzzleSlotDecorOption> Options = {{{Slot({EArenaTriggerKind::Button})}, 1.f}, {{Slot({EArenaTriggerKind::Destructible})}, 1.f}};
	FRandomStream Random(11);
	const FPuzzleSlotPlan Plan = PuzzleSlotPlanner::Plan(Carriers, Options, {{EArenaTriggerKind::Destructible, 3}}, Random);
	TestEqual(TEXT("Three destructibles"), CountPicks(Plan), 3);
	TestEqual(TEXT("Two decor swapped"), Plan.Swapped.Num(), 2);
	for (const TPair<int32, int32>& Swap : Plan.Swapped)
	{
		TestTrue(TEXT("Only decor is swapped"), Carriers[Swap.Key].bDecor);
		TestEqual(TEXT("... for decor with a destructible slot"), Swap.Value, 1);
	}

	FRandomStream Short(11);
	const FPuzzleSlotPlan Fewer = PuzzleSlotPlanner::Plan(Carriers, {}, {{EArenaTriggerKind::Destructible, 3}}, Short);
	TestEqual(TEXT("No options: as many as there are slots"), CountPicks(Fewer), 1);

	// A decor carrier whose slot already took a trigger is not swapped.
	const TArray<FPuzzleSlotCarrier> Busy = {Carrier(1, {Slot({EArenaTriggerKind::Button})}, true)};
	FRandomStream Busier(2);
	const FPuzzleSlotPlan Kept = PuzzleSlotPlanner::Plan(Busy, Options, {{EArenaTriggerKind::Button, 1}, {EArenaTriggerKind::Destructible, 1}}, Busier);
	TestEqual(TEXT("The button keeps its decor"), Kept.Swapped.Num(), 0);
	TestEqual(TEXT("... so no destructible"), Kept.Triggers.Num() == 2 ? Kept.Triggers[1].Num() : -1, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuzzleSlotsPlanStableTest, "TypicalShooter.PuzzleSlots.Plan.Stable", PuzzleSlotsPlanTest::Flags)
bool FPuzzleSlotsPlanStableTest::RunTest(const FString& Parameters)
{
	using namespace PuzzleSlotsPlanTest;
	TArray<FPuzzleSlotCarrier> Carriers;
	for (int32 Q = 0; Q < 8; ++Q)
	{
		Carriers.Add(Carrier(Q, {Slot({EArenaTriggerKind::Target, EArenaTriggerKind::Button})}, Q % 2 == 0));
	}
	const TArray<FPuzzleSlotNeed> Needs = {{EArenaTriggerKind::Target, 3}, {EArenaTriggerKind::Button, 2}};
	auto Describe = [&](const int32 Seed)
	{
		FRandomStream Random(Seed);
		FString Text;
		for (const TArray<FPuzzleSlotPick>& Picks : PuzzleSlotPlanner::Plan(Carriers, {}, Needs, Random).Triggers)
		{
			for (const FPuzzleSlotPick& Pick : Picks)
			{
				Text += FString::Printf(TEXT("%d,"), Pick.Carrier);
			}
			Text += TEXT("|");
		}
		return Text;
	};
	TestEqual(TEXT("The same plan for the same seed"), Describe(5), Describe(5));
	bool bVaries = false;
	for (int32 Seed = 6; Seed < 20 && !bVaries; ++Seed)
	{
		bVaries = Describe(Seed) != Describe(5);
	}
	TestTrue(TEXT("Other seeds pick other slots"), bVaries);
	return true;
}

#endif
