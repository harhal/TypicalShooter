// A block's puzzles fitted to its trigger slots (LevelGenerationRules B8): the trigger kind changes to one with slots (of
// the same form, an unused one first), the count shrinks to the slots, several slots of one tile serve; no slots: none.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Rooms/Puzzles/ArenaPuzzleFit.h"

namespace ArenaPuzzlesSlotsLimitTriggersTest
{
	using K = EArenaPuzzleKind;
	using T = EArenaTriggerKind;

	FPuzzleSlotCarrier MakeCarrier(const int32 X, const TArray<T>& SlotKinds)
	{
		FPuzzleSlotCarrier Carrier;
		Carrier.Cell = FLevelCell(X, 0, 0);
		for (const T Kind : SlotKinds)
		{
			Carrier.Slots.Add({FTransform::Identity, 1 << static_cast<int32>(Kind)});
		}
		return Carrier;
	}

	FArenaPuzzleSpec MakeSpec(const K Kind, const int32 Count)
	{
		FArenaPuzzleSpec Spec;
		Spec.Kind = Kind;
		Spec.TriggerCount = Count;
		return Spec;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesSlotsLimitTriggersTest, "TypicalShooter.ArenaPuzzles.SlotsLimitTriggers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FArenaPuzzlesSlotsLimitTriggersTest::RunTest(const FString& Parameters)
{
	using namespace ArenaPuzzlesSlotsLimitTriggersTest;
	const FRandomStream Random(5);
	TestEqual(TEXT("Same form: all buttons -> all destructibles"), ArenaPuzzleFit::WithTrigger(K::PressAllButtons, T::Destructible), K::DestroyAllObjects);
	TestEqual(TEXT("Same form: one target -> one button"), ArenaPuzzleFit::WithTrigger(K::HitTarget, T::Button), K::PressButton);
	TestEqual(TEXT("Timed buttons -> timed targets"), ArenaPuzzleFit::WithTrigger(K::PressAllButtonsTimed, T::Target), K::HitAllTargetsTimed);
	TestTrue(TEXT("Own first, unused before used, no second button"),
		ArenaPuzzleFit::GetTriggerOrder(T::Target, {T::Destructible, T::Button}) == TArray<T>({T::Target, T::Destructible}));
	TestTrue(TEXT("... all three when nothing is used"),
		ArenaPuzzleFit::GetTriggerOrder(T::Button, {}) == TArray<T>({T::Button, T::Target, T::Destructible}));

	// One tile with three target slots: three buttons become three targets, all on that tile, timed per trigger.
	{
		const TArray<FArenaPuzzleSpec> Fitted = ArenaPuzzleFit::Fit({MakeSpec(K::PressAllButtonsTimed, 3)},
			{MakeCarrier(0, {T::Target, T::Target, T::Target})}, {}, 6.f, Random);
		TestEqual(TEXT("Buttons without slots: targets"), Fitted[0].Kind, K::HitAllTargetsTimed);
		TestEqual(TEXT("Three slots of one tile serve"), Fitted[0].TriggerCount, 3);
		TestEqual(TEXT("Time per trigger"), Fitted[0].TimeLimit, 18.f);
	}
	// Fewer slots than rolled: fewer triggers.
	{
		const TArray<FArenaPuzzleSpec> Fitted = ArenaPuzzleFit::Fit({MakeSpec(K::DestroyAllObjects, 4)},
			{MakeCarrier(0, {T::Destructible}), MakeCarrier(1, {T::Destructible})}, {}, 6.f, Random);
		TestEqual(TEXT("Kind kept"), Fitted[0].Kind, K::DestroyAllObjects);
		TestEqual(TEXT("As many as the slots"), Fitted[0].TriggerCount, 2);
	}
	// A second puzzle whose kind has no slot left takes a kind no other puzzle uses.
	{
		const TArray<FArenaPuzzleSpec> Fitted = ArenaPuzzleFit::Fit({MakeSpec(K::HitTarget, 1), MakeSpec(K::PressButton, 1)},
			{MakeCarrier(0, {T::Target, T::Target}), MakeCarrier(1, {T::Destructible})}, {}, 6.f, Random);
		TestEqual(TEXT("First keeps its target"), Fitted[0].Kind, K::HitTarget);
		TestEqual(TEXT("Second: the unused destructible, not another target"), Fitted[1].Kind, K::DestroyObject);
	}
	// The earlier puzzle's slots are taken: a used kind only if nothing else is left.
	{
		const TArray<FArenaPuzzleSpec> Fitted = ArenaPuzzleFit::Fit({MakeSpec(K::HitTarget, 1), MakeSpec(K::PressButton, 1)},
			{MakeCarrier(0, {T::Target, T::Target})}, {}, 6.f, Random);
		TestEqual(TEXT("Only targets: the second repeats them"), Fitted[1].Kind, K::HitTarget);
		TestEqual(TEXT("... on the other slot"), Fitted[1].TriggerCount, 1);
	}
	// Decor may be swapped for decor with slots.
	{
		FPuzzleSlotCarrier Decor = MakeCarrier(0, {});
		Decor.bDecor = true;
		FPuzzleSlotDecorOption Option;
		Option.Slots = {{FTransform::Identity, 1 << static_cast<int32>(T::Button)}};
		const TArray<FArenaPuzzleSpec> Fitted = ArenaPuzzleFit::Fit({MakeSpec(K::PressButton, 1)}, {Decor}, {Option}, 6.f, Random);
		TestEqual(TEXT("Swappable decor counts as a slot"), Fitted[0].TriggerCount, 1);
	}
	// No slots at all; mechanisms stand in slots too (BiomeSettings R19).
	{
		const TArray<FArenaPuzzleSpec> Fitted = ArenaPuzzleFit::Fit({MakeSpec(K::HitTarget, 1), MakeSpec(K::PowerMechanisms, 2)}, {}, {}, 6.f, Random);
		TestEqual(TEXT("No slots: no triggers"), Fitted[0].TriggerCount, 0);
		TestEqual(TEXT("... no mechanisms"), Fitted[1].TriggerCount, 0);
	}
	// Mechanisms: as many as slots take them, else other triggers.
	{
		const TArray<FPuzzleSlotCarrier> Own = {MakeCarrier(0, {T::Mechanism})};
		const TArray<FArenaPuzzleSpec> Fewer = ArenaPuzzleFit::Fit({MakeSpec(K::PowerMechanisms, 2)}, Own, {}, 6.f, Random);
		TestTrue(TEXT("One slot: one mechanism"), Fewer[0].Kind == K::PowerMechanisms && Fewer[0].TriggerCount == 1);
		const TArray<FArenaPuzzleSpec> Other = ArenaPuzzleFit::Fit({MakeSpec(K::PowerMechanisms, 2)}, {MakeCarrier(0, {T::Button})}, {}, 6.f, Random);
		TestTrue(TEXT("No mechanism slots: buttons"), Other[0].Kind == K::PressAllButtons && Other[0].TriggerCount == 1);
	}
	return true;
}

#endif
