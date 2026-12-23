#include "UI/CharacterSheet/CharacterSheetRows.h"

#include "Math/UnitConversion.h"
#include "Stats/CharacterStats.h"
#include "UI/InventoryUISettings.h"

namespace CharacterSheetRows
{
	bool IsReduction(const ECharacterStat Stat)
	{
		return Stat == ECharacterStat::GrenadeCooldown || Stat == ECharacterStat::ShieldCooldown;
	}

	FText FormatNumber(const int32 Value, const bool bSign = false)
	{
		FNumberFormattingOptions Options = FNumberFormattingOptions::DefaultNoGrouping();
		Options.SetAlwaysSign(bSign);
		return FText::AsNumber(Value, &Options);
	}

	FCharacterSheetRow MakeHealthRow(const FHudHealth& Health)
	{
		const UInventoryUISettings& Settings = UInventoryUISettings::Get();
		const FText Value = FText::Format(Settings.HealthRowFormat, FormatNumber(FMath::CeilToInt(Health.Health)), FormatNumber(FMath::CeilToInt(Health.Max)));
		return {Settings.HealthName, Value, Health.Max <= 0.f};
	}
}

FText CharacterSheetRows::FormatStat(const ECharacterStat Stat, const float Value)
{
	const UInventoryUISettings& Settings = UInventoryUISettings::Get();
	const int32 Rounded = FMath::RoundToInt(Value);
	if (Stat == ECharacterStat::Armor)
	{
		const int32 Reduction = FMath::RoundToInt(FUnitConversion::Convert(CharacterStats::ArmorReduction(Value), EUnit::Multiplier, EUnit::Percentage));
		return Reduction > 0 ? FText::Format(Settings.ArmorRowFormat, FormatNumber(Rounded), FormatNumber(Reduction)) : FormatNumber(Rounded);
	}
	const int32 Shown = IsReduction(Stat) ? -Rounded : Rounded;
	return FText::Format(Settings.PercentFormat, FormatNumber(Shown, Shown != 0));
}

TArray<FCharacterSheetGroup> CharacterSheetRows::Build(const FCharacterSheet& Sheet)
{
	TArray<FCharacterSheetGroup> Groups;
	for (const FCharacterSheetGroupSetup& Setup : UInventoryUISettings::Get().StatGroups)
	{
		FCharacterSheetGroup& Group = Groups.AddDefaulted_GetRef();
		Group.Title = Setup.Title;
		if (Setup.bShowHealth)
		{
			Group.Rows.Add(MakeHealthRow(Sheet.Health));
		}
		for (const FCharacterSheetStatSetup& Row : Setup.Stats)
		{
			Group.Rows.Add({Row.Name, FormatStat(Row.Stat, Sheet[Row.Stat]), FMath::IsNearlyZero(Sheet[Row.Stat])});
		}
	}
	return Groups;
}
