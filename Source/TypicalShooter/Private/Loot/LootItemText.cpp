#include "Loot/LootItemText.h"

#include "Loot/LootGenerator.h"
#include "Loot/LootItemTemplate.h"
#include "Loot/LootModifier.h"
#include "Loot/LootRarity.h"
#include "Loot/LootSettings.h"

namespace LootItemTextPrivate
{
	FText Number(const float Value)
	{
		FNumberFormattingOptions Options;
		Options.MaximumFractionalDigits = GetDefault<ULootSettings>()->FractionDigits;
		Options.UseGrouping = false;
		return FText::AsNumber(Value, &Options);
	}

	/** The placeholders are the names of the fields they show. */
	FFormatNamedArguments ItemArguments(const FPowerGrid_ItemFragment& PowerGrid, const int32 Level, const ULootRarity* Rarity)
	{
		FFormatNamedArguments Args;
		Args.Add(GET_MEMBER_NAME_STRING_CHECKED(FPowerSourceParams, Power), PowerGrid.Source.Power);
		Args.Add(GET_MEMBER_NAME_STRING_CHECKED(FPowerSourceParams, Capacity), PowerGrid.Source.Capacity);
		Args.Add(GET_MEMBER_NAME_STRING_CHECKED(FPowerSourceParams, RefillTime), Number(PowerGrid.Source.RefillTime));
		Args.Add(GET_MEMBER_NAME_STRING_CHECKED(FPowerReceiverParams, RequiredPower), PowerGrid.Receiver.RequiredPower);
		Args.Add(GET_MEMBER_NAME_STRING_CHECKED(FPowerReceiverParams, MagazineSize), PowerGrid.Receiver.MagazineSize);
		Args.Add(GET_MEMBER_NAME_STRING_CHECKED(FPowerReceiverParams, ReloadTime), Number(PowerGrid.Receiver.ReloadTime));
		Args.Add(GET_MEMBER_NAME_STRING_CHECKED(FLootGenerationParams, Level), Level);
		Args.Add(GET_MEMBER_NAME_STRING_CHECKED(FLootGenerationParams, Rarity), Rarity ? Rarity->DisplayName : FText::GetEmpty());
		return Args;
	}

	FText ModifierLine(const FLootRolledModifier& Rolled)
	{
		FFormatNamedArguments Args;
		Args.Add(GET_MEMBER_NAME_STRING_CHECKED(FPowerThresholdEffect, Threshold), Rolled.Step.Threshold);
		for (int32 Index = 0; Index < Rolled.Step.StatBonuses.Num(); ++Index)
		{
			Args.Add(GetDefault<ULootSettings>()->BonusPlaceholder + FString::FromInt(Index), Number(Rolled.Step.StatBonuses[Index].Value));
		}
		return FText::Format(Rolled.Modifier->DescriptionLine, Args);
	}

	FText Description(const ULootItemTemplate& Template, const FPowerGrid_ItemFragment& PowerGrid,
		TConstArrayView<FLootRolledModifier> Rolled, const int32 Level, const ULootRarity* Rarity)
	{
		TArray<FText> Lines;
		if (!Template.DescriptionFormat.IsEmpty())
		{
			Lines.Add(FText::Format(Template.DescriptionFormat, ItemArguments(PowerGrid, Level, Rarity)));
		}
		for (const FLootRolledModifier& Entry : Rolled)
		{
			if (Entry.Modifier && !Entry.Modifier->DescriptionLine.IsEmpty())
			{
				Lines.Add(ModifierLine(Entry));
			}
		}
		return FText::Join(GetDefault<ULootSettings>()->LineSeparator, Lines);
	}

	UTexture2D* Icon(const ULootItemTemplate& Template, const ULootRarity* Rarity)
	{
		const TObjectPtr<UTexture2D>* ByRarity = Rarity ? Template.IconsByRarity.Find(Rarity) : nullptr;
		return ByRarity && *ByRarity ? ByRarity->Get() : Template.DefaultIcon.Get();
	}
}

FInfo_ItemFragment LootItemText::MakeInfo(const ULootItemTemplate& Template, const FPowerGrid_ItemFragment& PowerGrid,
	TConstArrayView<FLootRolledModifier> Rolled, const int32 Level, const ULootRarity* Rarity)
{
	FInfo_ItemFragment Info;
	Info.DisplayName = Template.DisplayName;
	Info.Description = LootItemTextPrivate::Description(Template, PowerGrid, Rolled, Level, Rarity);
	Info.Icon = LootItemTextPrivate::Icon(Template, Rarity);
	return Info;
}
