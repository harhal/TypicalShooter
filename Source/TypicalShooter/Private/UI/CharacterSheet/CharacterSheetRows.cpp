#include "UI/CharacterSheet/CharacterSheetRows.h"

#include "Math/UnitConversion.h"
#include "Stats/CharacterStats.h"
#include "UI/InventoryUISettings.h"

namespace CharacterSheetRows
{
	FText FormatNumber(const int32 Value)
	{
		const FNumberFormattingOptions Options = FNumberFormattingOptions::DefaultNoGrouping();
		return FText::AsNumber(Value, &Options);
	}

	FCharacterSheetRow MakeHealthRow(const FHudHealth& Health)
	{
		const UInventoryUISettings& Settings = UInventoryUISettings::Get();
		const FText Value = FText::Format(Settings.HealthRowFormat, FormatNumber(FMath::CeilToInt(Health.Health)), FormatNumber(FMath::CeilToInt(Health.Max)));
		return {Settings.HealthName, Value, Health.Max <= 0.f};
	}

	FCharacterSheetRow MakeArmorRow(const float Armor)
	{
		const UInventoryUISettings& Settings = UInventoryUISettings::Get();
		const FText Points = FormatNumber(FMath::RoundToInt(Armor));
		const int32 Reduction = FMath::RoundToInt(FUnitConversion::Convert(CharacterStats::ArmorReduction(Armor), EUnit::Multiplier, EUnit::Percentage));
		return {Settings.ArmorName, Reduction > 0 ? FText::Format(Settings.ArmorRowFormat, Points, FormatNumber(Reduction)) : Points,
			FMath::IsNearlyZero(Armor)};
	}
}

TArray<FCharacterSheetRow> CharacterSheetRows::Build(const FCharacterSheet& Sheet)
{
	return {MakeHealthRow(Sheet.Health), MakeArmorRow(Sheet.Armor)};
}
