#include "Stats/CharacterStatBonus.h"

#include "Stats/CharacterStatSettings.h"

FText FCharacterStatBonus::Describe() const
{
	const UCharacterStatSettings& Settings = *GetDefault<UCharacterStatSettings>();
	FNumberFormattingOptions Options;
	Options.AlwaysSign = true;
	Options.MaximumFractionalDigits = 1;
	return FText::Format(Stat == ECharacterStat::Armor ? Settings.PointsFormat : Settings.PercentFormat,
		StaticEnum<ECharacterStat>()->GetDisplayNameTextByValue(static_cast<int64>(Stat)), FText::AsNumber(Value, &Options));
}
