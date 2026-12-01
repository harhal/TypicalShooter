#include "Stats/CharacterStatBonus.h"

#define LOCTEXT_NAMESPACE "CharacterStatBonus"

FText FCharacterStatBonus::Describe() const
{
	const FText Name = StaticEnum<ECharacterStat>()->GetDisplayNameTextByValue(static_cast<int64>(Stat));
	const FText Sign = Value >= 0.f ? FText::FromString(TEXT("+")) : FText::GetEmpty();
	FNumberFormattingOptions Options;
	Options.MaximumFractionalDigits = 1;
	const FText Number = FText::AsNumber(Value, &Options);
	return Stat == ECharacterStat::Armor
		? FText::Format(LOCTEXT("Points", "{0} {1}{2}"), Name, Sign, Number)
		: FText::Format(LOCTEXT("Percent", "{0} {1}{2}%"), Name, Sign, Number);
}

#undef LOCTEXT_NAMESPACE
