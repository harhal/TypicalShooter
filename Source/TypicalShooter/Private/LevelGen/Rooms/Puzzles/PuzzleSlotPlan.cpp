// Which tile slots an arena's puzzle triggers take (PuzzleSlots R7, R8).

#include "LevelGen/Rooms/Puzzles/PuzzleSlotPlan.h"

namespace PuzzleSlotPlanPrivate
{
	/** The planner's running state: taken slots, swapped decor and triggers per cell. */
	struct FState
	{
		const TArray<FPuzzleSlotCarrier>& Carriers;
		const TArray<FPuzzleSlotDecorOption>& Options;
		FRandomStream& Random;
		FPuzzleSlotPlan Plan;
		TArray<TSet<int32>> Taken;
		TArray<FLevelCell> Cells;
		TArray<int32> CellTriggers;

		FState(const TArray<FPuzzleSlotCarrier>& InCarriers, const TArray<FPuzzleSlotDecorOption>& InOptions, FRandomStream& InRandom)
			: Carriers(InCarriers), Options(InOptions), Random(InRandom)
		{
			Taken.SetNum(Carriers.Num());
		}

		const TArray<FLevelTileSlot>& GetSlots(const int32 Carrier) const
		{
			const int32* Option = Plan.Swapped.Find(Carrier);
			return Option ? Options[*Option].Slots : Carriers[Carrier].Slots;
		}

		int32 GetCellTriggers(const FLevelCell& Cell) const
		{
			const int32 Index = Cells.IndexOfByKey(Cell);
			return Index == INDEX_NONE ? 0 : CellTriggers[Index];
		}

		void CountTrigger(const FLevelCell& Cell)
		{
			int32 Index = Cells.IndexOfByKey(Cell);
			if (Index == INDEX_NONE)
			{
				Index = Cells.Add(Cell);
				CellTriggers.Add(0);
			}
			++CellTriggers[Index];
		}

		/** Of the candidates, one at random among those in the cells with the fewest triggers. */
		template <typename TCandidate, typename TGetCarrier>
		const TCandidate* PickLeastCrowded(const TArray<TCandidate>& Candidates, TGetCarrier GetCarrier) const
		{
			TArray<const TCandidate*> Best;
			int32 BestCount = MAX_int32;
			for (const TCandidate& Candidate : Candidates)
			{
				const int32 Count = GetCellTriggers(Carriers[GetCarrier(Candidate)].Cell);
				if (Count < BestCount)
				{
					BestCount = Count;
					Best.Reset();
				}
				if (Count == BestCount)
				{
					Best.Add(&Candidate);
				}
			}
			return Best.IsEmpty() ? nullptr : Best[Random.RandHelper(Best.Num())];
		}

		/** A free slot taking Kind: (carrier, slot), or none. */
		bool TakeSlot(const EArenaTriggerKind Kind, FPuzzleSlotPick& Pick)
		{
			TArray<TPair<int32, int32>> Free;
			for (int32 Carrier = 0; Carrier < Carriers.Num(); ++Carrier)
			{
				const TArray<FLevelTileSlot>& Slots = GetSlots(Carrier);
				for (int32 Slot = 0; Slot < Slots.Num(); ++Slot)
				{
					if (!Taken[Carrier].Contains(Slot) && Slots[Slot].Accepts(Kind))
					{
						Free.Emplace(Carrier, Slot);
					}
				}
			}
			const TPair<int32, int32>* Chosen = PickLeastCrowded(Free, [](const TPair<int32, int32>& Entry) { return Entry.Key; });
			if (!Chosen)
			{
				return false;
			}
			Taken[Chosen->Key].Add(Chosen->Value);
			CountTrigger(Carriers[Chosen->Key].Cell);
			Pick.Carrier = Chosen->Key;
			Pick.Transform = GetSlots(Chosen->Key)[Chosen->Value].Transform * Carriers[Chosen->Key].Transform;
			// A chamfer is stretched to its length; what stands in its slot is not.
			Pick.Transform.SetScale3D(GetSlots(Chosen->Key)[Chosen->Value].Transform.GetScale3D());
			return true;
		}

		/** Swaps an untouched decor carrier for a decor option with a slot taking Kind (R8). */
		bool Supply(const EArenaTriggerKind Kind)
		{
			TArray<int32> Fitting;
			float Total = 0.f;
			for (int32 Option = 0; Option < Options.Num(); ++Option)
			{
				const bool bFits = Options[Option].Weight > 0.f && Options[Option].Slots.ContainsByPredicate([Kind](const FLevelTileSlot& Slot)
				{
					return Slot.Accepts(Kind);
				});
				if (bFits)
				{
					Fitting.Add(Option);
					Total += Options[Option].Weight;
				}
			}
			TArray<int32> Decor;
			for (int32 Carrier = 0; Carrier < Carriers.Num(); ++Carrier)
			{
				if (Carriers[Carrier].bDecor && Taken[Carrier].IsEmpty() && !Plan.Swapped.Contains(Carrier))
				{
					Decor.Add(Carrier);
				}
			}
			const int32* Carrier = Fitting.IsEmpty() ? nullptr : PickLeastCrowded(Decor, [](const int32 Entry) { return Entry; });
			if (!Carrier)
			{
				return false;
			}
			float Roll = Random.FRand() * Total;
			int32 Chosen = Fitting.Last();
			for (const int32 Option : Fitting)
			{
				Roll -= Options[Option].Weight;
				if (Roll < 0.f)
				{
					Chosen = Option;
					break;
				}
			}
			Plan.Swapped.Add(*Carrier, Chosen);
			return true;
		}
	};
}

FPuzzleSlotPlan PuzzleSlotPlanner::Plan(const TArray<FPuzzleSlotCarrier>& Carriers, const TArray<FPuzzleSlotDecorOption>& Options,
	const TArray<FPuzzleSlotNeed>& Needs, FRandomStream& Random)
{
	PuzzleSlotPlanPrivate::FState State(Carriers, Options, Random);
	for (const FPuzzleSlotNeed& Need : Needs)
	{
		TArray<FPuzzleSlotPick>& Picks = State.Plan.Triggers.AddDefaulted_GetRef();
		while (Picks.Num() < Need.Count)
		{
			FPuzzleSlotPick Pick;
			if (State.TakeSlot(Need.Kind, Pick) || (State.Supply(Need.Kind) && State.TakeSlot(Need.Kind, Pick)))
			{
				Picks.Add(Pick);
			}
			else
			{
				break;
			}
		}
	}
	return MoveTemp(State.Plan);
}
