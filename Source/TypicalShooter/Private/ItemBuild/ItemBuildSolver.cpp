#include "ItemBuild/ItemBuildSolver.h"

#include "ItemBuild/ItemBuildFragment.h"
#include "Algo/AllOf.h"
#include "ItemBuild/ItemBuildSettings.h"
#include "ItemBuild/ItemBuildTags.h"

namespace ItemBuildSolver
{
	namespace Private
	{
		struct FSum
		{
			float Added = 0.f;
			float Share = 0.f;
		};

		struct FReplacement
		{
			int32 Giver = INDEX_NONE;
			TInstancedStruct<FItemBehavior> Behavior;
		};

		/** Everything a base got from its upgrades. */
		struct FGains
		{
			TMap<FGameplayTag, FSum> Changes;
			FInheritedTagContainer Traits;
			/** By the kind of the behaviour. */
			TMap<const UScriptStruct*, FReplacement> Replacements;
		};

		/** The first giver wins: the upgrades of a base are numbered clockwise from the right face (R14). */
		void Replace(FGains& Gains, const FItemContribution& Contribution, const int32 Giver)
		{
			for (const TInstancedStruct<FItemBehavior>& Behavior : Contribution.Replacements)
			{
				if (!Behavior.IsValid())
				{
					continue;
				}
				FReplacement& Current = Gains.Replacements.FindOrAdd(Behavior.GetScriptStruct());
				if (Current.Giver == INDEX_NONE || Giver < Current.Giver)
				{
					Current = { Giver, Behavior };
				}
			}
		}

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
			Gains.Traits.Added.AppendTags(Contribution.Traits.Added);
			Gains.Traits.Removed.AppendTags(Contribution.Traits.Removed);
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
				for (const FItemBaseRule& Rule : Items[Nodes[Node].Item].Build->Rules)
				{
					const float Times = Holds(Rule.Contribution, Values[Node]) ? CountTimes(Rule, Values[Node]) : 0.f;
					if (Times > 0.f)
					{
						Give(Gains[Node], Rule.Contribution, nullptr, Times);
						Replace(Gains[Node], Rule.Contribution, Nodes.Num()); // after every upgrade
					}
				}
			}
		}

		/** Removed tags go last, with their children: they win over everything added (R14). */
		FGameplayTagContainer CombineTraits(const FGameplayTagContainer& Own, const FInheritedTagContainer& Gains)
		{
			FInheritedTagContainer Parent;
			Parent.CombinedTags = Own;
			Parent.CombinedTags.AppendTags(Gains.Added);
			FInheritedTagContainer Result;
			Result.Removed = Gains.Removed;
			Result.UpdateInheritedTagProperties(&Parent);
			return Result.CombinedTags;
		}

		/** Own numbers, the slot's supply, what the base gives through Port (R47; null for the root), the gains, the
		 *  limits. Only the properties the item has: a gain in another one is ignored (R12). */
		FItemBuildValues Combine(const FItemBuild_ItemFragment& Own, const FItemBuildValues* Base, const FItemPort* Port,
			const FGains& Gains, const UItemBuildSettings& Settings, const FItemSupply& Supply)
		{
			FItemBuildValues Result;
			for (const FItemOwnProperty& Property : Own.Properties)
			{
				const FSum Sum = Gains.Changes.FindRef(Property.Property);
				const float Given = Base && Port && Port->Gives.HasTagExact(Property.Property) ? Base->Get(Property.Property) : 0.f;
				const float Supplied = Property.Property == Supply.Property ? Supply.Value : 0.f;
				const float Value = (Property.Value + Supplied + Given + Sum.Added) * (1.f + Sum.Share);
				Result.Properties.Add(Property.Property, Settings.ClampValue(Property.Property, Value));
			}
			Result.Traits = CombineTraits(Own.Traits, Gains.Traits);
			for (const TPair<const UScriptStruct*, FReplacement>& Each : Gains.Replacements)
			{
				Result.Replacements.Add(Each.Value.Behavior);
			}
			return Result;
		}

		/** The slot feeds the item in it and, through weapon ports, the weapons linked to it (R46). */
		bool IsSupplied(const FItemUpgradeNode& Node)
		{
			return !Node.Port || Node.Port->Role == ItemBuildTags::Item_Role_Weapon;
		}

		/** Bases come before their upgrades, so a number they give is ready when it is needed. */
		TArray<FItemBuildValues> CombineAll(TConstArrayView<FItemBuildPlacement> Items, TConstArrayView<FItemUpgradeNode> Nodes,
			const TArray<FGains>& Gains, const UItemBuildSettings& Settings, const FItemSupply& Supply)
		{
			TArray<FItemBuildValues> Values;
			Values.SetNum(Nodes.Num());
			for (int32 Node = 0; Node < Nodes.Num(); ++Node)
			{
				const FItemBuildValues* Base = Nodes[Node].Parent != INDEX_NONE ? &Values[Nodes[Node].Parent] : nullptr;
				Values[Node] = Combine(*Items[Nodes[Node].Item].Build, Base, Nodes[Node].Port, Gains[Node], Settings, IsSupplied(Nodes[Node]) ? Supply : FItemSupply());
			}
			return Values;
		}
	}

	TArray<FItemBuildValues> Solve(TConstArrayView<FItemBuildPlacement> Items, TConstArrayView<FItemUpgradeNode> Nodes, const UItemBuildSettings& Settings,
		const FItemSupply& Supply)
	{
		using namespace Private;
		TArray<FGains> Gains;
		Gains.SetNum(Nodes.Num());
		const auto GiveAll = [&](TFunctionRef<bool(int32 Node, const FItemContribution&)> IsGiven)
		{
			// The root upgrades nothing.
			for (int32 Node = 1; Node < Nodes.Num(); ++Node)
			{
				const FItemPort* Port = Nodes[Node].Port;
				for (const FItemUpgradeContribution& Contribution : Items[Nodes[Node].Item].Build->Contributions)
				{
					if (Contribution.Roles.HasTagExact(Port->Role) && IsGiven(Node, Contribution))
					{
						Give(Gains[Nodes[Node].Parent], Contribution, Port, 1.f);
						Replace(Gains[Nodes[Node].Parent], Contribution, Node);
					}
				}
			}
		};

		GiveAll([](int32, const FItemContribution& Contribution) { return Contribution.Conditions.IsEmpty(); });
		const TArray<FItemBuildValues> Unconditional = CombineAll(Items, Nodes, Gains, Settings, Supply);
		GiveAll([&Unconditional](const int32 Node, const FItemContribution& Contribution)
		{
			return !Contribution.Conditions.IsEmpty() && Holds(Contribution, Unconditional[Node]);
		});
		GiveOwnRules(Items, Nodes, Unconditional, Gains);
		return CombineAll(Items, Nodes, Gains, Settings, Supply);
	}
}
