#include "UI/ItemInfo/ItemInfoDisplay.h"

#include "Algo/AllOf.h"
#include "InventoryItem.h"
#include "ItemBuild/ItemBuildComponent.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "ItemBuild/ItemBuildSettings.h"
#include "ItemBuild/ItemBuildText.h"
#include "UI/ItemInfo/ItemInfoSettings.h"

namespace ItemInfoDisplay
{
	namespace Private
	{
		/** In words, once; nothing for a tag nobody described. */
		void AddTag(const FItemTagLook* Look, TArray<FItemInfoTag>& Out)
		{
			if (Look && !Out.ContainsByPredicate([Look](const FItemInfoTag& Each) { return Each.Name.EqualTo(Look->Name); }))
			{
				Out.Add({ Look->Name, Look->Color });
			}
		}

		FText GetTraitName(const FGameplayTag& Trait)
		{
			const FItemTraitInfo* Info = GetDefault<UItemBuildSettings>()->FindTrait(Trait);
			return Info ? Info->Name : FText::FromName(Trait.GetTagLeafName());
		}

		/** One use of the item and the build it is in. */
		struct FUse
		{
			const FItemSlotBuild* Build = nullptr;
			const FItemBuildUse* Use = nullptr;
		};

		TArray<FUse> FindUses(const UInventoryItem& Item, const UItemBuildComponent* Builds)
		{
			TArray<FUse> Found;
			for (const FItemSlotBuild& Build : Builds ? Builds->GetSlotBuilds() : TConstArrayView<FItemSlotBuild>())
			{
				for (const FItemBuildUse& Use : Build.Uses)
				{
					if (Use.Item.Get() == &Item)
					{
						Found.Add({ &Build, &Use });
					}
				}
			}
			return Found;
		}

		class FDescriber
		{
		public:
			FDescriber(const UInventoryItem& Item, const FItemBuild_ItemFragment& InBuild, const UItemBuildComponent* Builds)
				: Build(InBuild)
				, Uses(FindUses(Item, Builds))
			{
				for (const FItemOwnProperty& Property : Build.Properties)
				{
					Numbers.Add(Property.Property, Property.Value);
				}
				Checked = Numbers;
				if (!Uses.IsEmpty())
				{
					Numbers = Uses[0].Use->Values.Properties;
					Checked = Uses[0].Use->Values.Checked;
				}
			}

			FItemInfoDisplay Describe() const
			{
				FItemInfoDisplay Display;
				AddTags(Display);
				for (const FItemPropertyInfo& Info : Settings.Properties)
				{
					AddNumber(Info, Display.Numbers);
				}
				for (const FItemUpgradeContribution& Given : Build.Contributions)
				{
					AddGain(Given, [&Given](const FItemBuildUse& Use) { return Given.Roles.HasTagExact(Use.Role); }, Display.Gains);
				}
				for (const FItemBaseRule& Rule : Build.Rules)
				{
					AddGain(Rule.Contribution, [](const FItemBuildUse&) { return true; }, Display.Gains);
				}
				return Display;
			}

		private:
			void AddTags(FItemInfoDisplay& Out) const
			{
				for (const FGameplayTag& Role : Build.Roles)
				{
					AddTag(Settings.FindRole(Role), Out.Roles);
				}
				for (const FItemPort& Port : Build.Ports)
				{
					AddTag(Settings.FindLook(Port.Role.IsValid() ? Port.Role : Port.Resource), Out.Ports);
				}
				for (const FGameplayTag& Trait : Uses.IsEmpty() ? Build.Traits : Uses[0].Use->Values.Traits)
				{
					Out.Traits.Add(GetTraitName(Trait));
				}
			}

			void AddNumber(const FItemPropertyInfo& Info, TArray<FItemInfoNumber>& Out) const
			{
				const float* Value = Numbers.Find(Info.Property);
				if (!Value)
				{
					return;
				}
				FText Parts;
				if (!Uses.IsEmpty())
				{
					const TArray<FItemBuildUse>& Nodes = Uses[0].Build->Uses;
					Parts = ItemBuildText::JoinParts(Info, Uses[0].Use->Values.Parts.FindRef(Info.Property), [&Nodes](const int32 Node)
					{
						const UInventoryItem* Giver = Nodes[Node].Item.Get();
						return Giver ? Giver->GetItemName() : FText::GetEmpty();
					});
				}
				if (!Parts.IsEmpty() || (*Value != 0.f && !Info.bMinor))
				{
					Out.Add({ Info.Name, Info.Format(*Value), Parts });
				}
			}

			void AddGain(const FItemContribution& Given, TFunctionRef<bool(const FItemBuildUse&)> IsGivenIn, TArray<FItemInfoGain>& Out) const
			{
				if (Given.Conditions.IsEmpty())
				{
					return; // the description tells about it
				}
				const bool bWorks = Uses.ContainsByPredicate([&Given, &IsGivenIn](const FUse& Each)
				{
					return IsGivenIn(*Each.Use) && Algo::AllOf(Given.Conditions, [&Each](const FItemCondition& Condition)
					{
						return ItemBuildSolver::IsMet(Condition, Each.Use->Values.Checked);
					});
				});
				Out.Add({ WriteGiven(Given), WriteConditions(Given), bWorks });
			}

			FText WriteGiven(const FItemContribution& Given) const
			{
				const UItemInfoSettings& Texts = UItemInfoSettings::Get();
				TArray<FText> Written;
				for (const FItemPropertyChange& Change : Given.Changes)
				{
					if (const FItemPropertyInfo* Info = Settings.FindProperty(Change.Property))
					{
						Written.Add(FText::Format(Texts.ChangeFormat, Info->Name, ItemBuildText::WriteChange(*Info, Change.Kind, Change.Value)));
					}
				}
				for (const FGameplayTag& Trait : Given.Traits.Added)
				{
					Written.Add(GetTraitName(Trait));
				}
				for (const FGameplayTag& Trait : Given.Traits.Removed)
				{
					Written.Add(FText::Format(Texts.RemovedTraitFormat, GetTraitName(Trait)));
				}
				return FText::Join(Settings.PartTexts.Separator, Written);
			}

			FText WriteConditions(const FItemContribution& Given) const
			{
				TArray<FText> Written;
				for (const FItemCondition& Condition : Given.Conditions)
				{
					if (const FItemPropertyInfo* Info = Settings.FindProperty(Condition.Property))
					{
						Written.Add(FText::Format(UItemInfoSettings::Get().ConditionFormat, Info->Name, Info->Format(Checked.FindRef(Condition.Property)),
							Info->Format(Condition.Minimum)));
					}
				}
				return FText::Join(Settings.PartTexts.Separator, Written);
			}

			const UItemBuildSettings& Settings = *GetDefault<UItemBuildSettings>();
			const FItemBuild_ItemFragment& Build;
			const TArray<FUse> Uses;
			TMap<FGameplayTag, float> Numbers;
			/** What the conditions look at. */
			TMap<FGameplayTag, float> Checked;
		};
	}

	FItemInfoDisplay Build(const UInventoryItem& Item, const UItemBuildComponent* Builds)
	{
		const FInventoryItemManifest* Manifest = Item.GetItemManifest();
		const FItemBuild_ItemFragment* Fragment = Manifest ? Manifest->GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
		FItemInfoDisplay Display = Fragment ? Private::FDescriber(Item, *Fragment, Builds).Describe() : FItemInfoDisplay();
		if (const FTags_ItemFragment* Tags = Manifest ? Manifest->GetFragmentOfType<FTags_ItemFragment>() : nullptr)
		{
			for (const FGameplayTag& Kind : Tags->Tags)
			{
				Private::AddTag(GetDefault<UItemBuildSettings>()->FindLook(Kind), Display.Kinds);
			}
		}
		return Display;
	}
}
