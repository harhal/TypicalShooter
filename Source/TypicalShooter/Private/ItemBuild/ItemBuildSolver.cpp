#include "ItemBuild/ItemBuildSolver.h"

#include "ItemBuild/ItemBuildFragment.h"
#include "Algo/AllOf.h"
#include "ItemBuild/ItemBuildSettings.h"

namespace ItemBuildSolver
{
	namespace Private
	{
		struct FSum
		{
			float Added = 0.f;
			float Share = 0.f;
		};

		/** Everything a base got from its upgrades. */
		struct FGains
		{
			TMap<FGameplayTag, FSum> Changes;
			FGameplayTagContainer AddedTraits;
			FGameplayTagContainer DisabledTraits;
		};

		/** Port = where the contribution comes in, null for the base's own rule (R12); Times = how many times its numbers count. */
		void Give(FGains& Gains, const FItemContribution& Contribution, const FItemPort* Port, const float Times)
		{
			for (const FItemPropertyChange& Change : Contribution.Changes)
			{
				const FItemPortRule* Rule = Port
					? Port->Rules.FindByPredicate([&Change](const FItemPortRule& Each) { return Each.Property == Change.Property; }) : nullptr;
				FSum& Sum = Gains.Changes.FindOrAdd(Rule && Rule->Target.IsValid() ? Rule->Target : Change.Property);
				const float Value = Change.Value * Times * (Rule ? Rule->Multiplier : 1.f);
				(Change.Kind == EItemContributionKind::Share ? Sum.Share : Sum.Added) += Value;
			}
			Gains.AddedTraits.AppendTags(Contribution.AddedTraits);
			Gains.DisabledTraits.AppendTags(Contribution.DisabledTraits);
		}

		bool Holds(const FItemContribution& Contribution, const FItemBuildValues& Values)
		{
			return Algo::AllOf(Contribution.Conditions, [&Values](const FItemCondition& Condition)
			{
				const float* Value = Values.Properties.Find(Condition.Property);
				return Value && *Value >= Condition.Minimum;
			});
		}

		/** How many times the rule's numbers count (R13). */
		float CountTimes(const FItemBaseRule& Rule, const FItemBuildValues& Values)
		{
			if (!Rule.PerProperty.IsValid())
			{
				return 1.f;
			}
			return Rule.Step > 0.f ? FMath::Max(0.f, FMath::FloorToFloat((Values.Get(Rule.PerProperty) - Rule.From) / Rule.Step)) : 0.f;
		}

		/** What the bases give themselves, by the numbers in Values. */
		void GiveOwnRules(TConstArrayView<FItemBuildPlacement> Items, TConstArrayView<FItemUpgradeNode> Nodes,
			const TArray<FItemBuildValues>& Values, TArray<FGains>& Gains)
		{
			for (int32 Node = 0; Node < Nodes.Num(); ++Node)
			{
				const FItemBase_ItemFragment* Own = Items[Nodes[Node].Item].Base;
				if (!Own)
				{
					continue;
				}
				for (const FItemBaseRule& Rule : Own->Rules)
				{
					const float Times = Holds(Rule.Contribution, Values[Node]) ? CountTimes(Rule, Values[Node]) : 0.f;
					if (Times > 0.f)
					{
						Give(Gains[Node], Rule.Contribution, nullptr, Times);
					}
				}
			}
		}

		/** Own numbers, the base's inherited ones, the gains, the limits. Only the properties the item has: a gain in another
		 *  one is ignored (R12). */
		FItemBuildValues Combine(const FItemBase_ItemFragment& Own, const FItemBuildValues* Base, const FGains& Gains, const UItemBuildSettings& Settings)
		{
			FItemBuildValues Result;
			for (const FItemOwnProperty& Property : Own.Properties)
			{
				const FSum Sum = Gains.Changes.FindRef(Property.Property);
				const float Inherited = Base && Property.bInheritsFromBase ? Base->Get(Property.Property) : 0.f;
				const float Value = (Property.Value + Inherited + Sum.Added) * (1.f + Sum.Share);
				Result.Properties.Add(Property.Property, Settings.ClampValue(Property.Property, Value));
			}
			Result.Traits = Own.Traits;
			Result.Traits.AppendTags(Gains.AddedTraits);
			Result.Traits.RemoveTags(Gains.DisabledTraits);
			return Result;
		}

		/** Bases come before their upgrades, so an inherited number is ready when it is needed. */
		TArray<FItemBuildValues> CombineAll(TConstArrayView<FItemBuildPlacement> Items, TConstArrayView<FItemUpgradeNode> Nodes,
			const TArray<FGains>& Gains, const UItemBuildSettings& Settings)
		{
			TArray<FItemBuildValues> Values;
			Values.SetNum(Nodes.Num());
			for (int32 Node = 0; Node < Nodes.Num(); ++Node)
			{
				const FItemBase_ItemFragment* Own = Items[Nodes[Node].Item].Base;
				const FItemBuildValues* Base = Nodes[Node].Parent != INDEX_NONE ? &Values[Nodes[Node].Parent] : nullptr;
				Values[Node] = Own ? Combine(*Own, Base, Gains[Node], Settings) : FItemBuildValues();
			}
			return Values;
		}
	}

	TArray<FItemBuildValues> Solve(TConstArrayView<FItemBuildPlacement> Items, TConstArrayView<FItemUpgradeNode> Nodes, const UItemBuildSettings& Settings)
	{
		using namespace Private;
		TArray<FGains> Gains;
		Gains.SetNum(Nodes.Num());
		const auto GiveAll = [&](TFunctionRef<bool(int32 Node, const FItemContribution&)> IsGiven)
		{
			for (int32 Node = 0; Node < Nodes.Num(); ++Node)
			{
				const FItemUpgrade_ItemFragment* Upgrade = Nodes[Node].Parent != INDEX_NONE ? Items[Nodes[Node].Item].Upgrade : nullptr;
				if (!Upgrade)
				{
					continue;
				}
				for (const FItemContribution& Contribution : Upgrade->Contributions)
				{
					if (IsGiven(Node, Contribution))
					{
						Give(Gains[Nodes[Node].Parent], Contribution, Nodes[Node].Port, 1.f);
					}
				}
			}
		};

		GiveAll([](int32, const FItemContribution& Contribution) { return Contribution.Conditions.IsEmpty(); });
		const TArray<FItemBuildValues> Unconditional = CombineAll(Items, Nodes, Gains, Settings);
		GiveAll([&Unconditional](const int32 Node, const FItemContribution& Contribution)
		{
			return !Contribution.Conditions.IsEmpty() && Holds(Contribution, Unconditional[Node]);
		});
		GiveOwnRules(Items, Nodes, Unconditional, Gains);
		return CombineAll(Items, Nodes, Gains, Settings);
	}
}
