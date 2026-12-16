#include "LevelGen/Rooms/Puzzles/ArenaPuzzleFit.h"

namespace ArenaPuzzleFitImpl
{
	using K = EArenaPuzzleKind;
	using T = EArenaTriggerKind;

	enum class EForm : uint8 { One, All, Timed };

	EForm GetForm(const EArenaPuzzleKind Kind)
	{
		return ArenaPuzzles::IsSingle(Kind) ? EForm::One : ArenaPuzzles::IsTimed(Kind) ? EForm::Timed : EForm::All;
	}

	/** Placed triggers of the last need when Needs are planned together. */
	int32 CountLast(const TArray<FPuzzleSlotCarrier>& Carriers, const TArray<FPuzzleSlotDecorOption>& Options,
		const TArray<FPuzzleSlotNeed>& Needs, FRandomStream Random)
	{
		const FPuzzleSlotPlan Plan = PuzzleSlotPlanner::Plan(Carriers, Options, Needs, Random);
		return Plan.Triggers.IsEmpty() ? 0 : Plan.Triggers.Last().Num();
	}
}

EArenaPuzzleKind ArenaPuzzleFit::WithTrigger(const EArenaPuzzleKind Kind, const EArenaTriggerKind Trigger)
{
	using namespace ArenaPuzzleFitImpl;
	if (Trigger == T::Mechanism)
	{
		return K::PowerMechanisms;
	}
	switch (GetForm(Kind))
	{
	case EForm::One:
		return Trigger == T::Button ? K::PressButton : Trigger == T::Destructible ? K::DestroyObject : K::HitTarget;
	case EForm::Timed:
		return Trigger == T::Button ? K::PressAllButtonsTimed : Trigger == T::Destructible ? K::DestroyAllObjects : K::HitAllTargetsTimed;
	default:
		return Trigger == T::Button ? K::PressAllButtons : Trigger == T::Destructible ? K::DestroyAllObjects : K::HitAllTargetsTimed;
	}
}

TArray<EArenaTriggerKind> ArenaPuzzleFit::GetTriggerOrder(const EArenaTriggerKind Own, const TArray<EArenaTriggerKind>& UsedByOthers)
{
	using namespace ArenaPuzzleFitImpl;
	TArray<EArenaTriggerKind> Order = {Own};
	for (const bool bUsed : {false, true})
	{
		for (const EArenaTriggerKind Kind : {T::Target, T::Destructible, T::Button})
		{
			const bool bSecondButton = Kind == T::Button && UsedByOthers.Contains(T::Button);
			if (Kind != Own && UsedByOthers.Contains(Kind) == bUsed && !bSecondButton)
			{
				Order.Add(Kind);
			}
		}
	}
	return Order;
}

TArray<FArenaPuzzleSpec> ArenaPuzzleFit::Fit(const TArray<FArenaPuzzleSpec>& Specs, const TArray<FPuzzleSlotCarrier>& Carriers,
	const TArray<FPuzzleSlotDecorOption>& Options, const float TimePerTrigger, const FRandomStream Random)
{
	using namespace ArenaPuzzleFitImpl;
	TArray<FArenaPuzzleSpec> Result = Specs;
	TArray<FPuzzleSlotNeed> Needs;
	TArray<EArenaTriggerKind> Used;
	for (FArenaPuzzleSpec& Spec : Result)
	{
		const EArenaTriggerKind Own = ArenaPuzzles::GetTriggerKind(Spec.Kind);
		int32 Placed = 0;
		for (const EArenaTriggerKind Trigger : GetTriggerOrder(Own, Used))
		{
			TArray<FPuzzleSlotNeed> Trial = Needs;
			Trial.Add({Trigger, Spec.TriggerCount});
			Placed = CountLast(Carriers, Options, Trial, Random);
			if (Placed > 0)
			{
				Spec.Kind = WithTrigger(Spec.Kind, Trigger);
				break;
			}
		}
		Spec.TriggerCount = Placed;
		Spec.TimeLimit = ArenaPuzzles::IsTimed(Spec.Kind) ? Placed * TimePerTrigger : 0.f;
		if (Placed > 0)
		{
			const EArenaTriggerKind Trigger = ArenaPuzzles::GetTriggerKind(Spec.Kind);
			Needs.Add({Trigger, Placed});
			Used.Add(Trigger);
		}
	}
	return Result;
}
