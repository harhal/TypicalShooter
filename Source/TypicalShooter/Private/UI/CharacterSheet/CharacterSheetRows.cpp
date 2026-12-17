#include "UI/CharacterSheet/CharacterSheetRows.h"

#include "Stats/CharacterStats.h"

#define LOCTEXT_NAMESPACE "CharacterSheet"

namespace CharacterSheetRows
{
	bool IsReduction(const ECharacterStat Stat)
	{
		return Stat == ECharacterStat::GrenadeCooldown || Stat == ECharacterStat::ShieldCooldown;
	}

	FCharacterSheetRow MakeRow(const FCharacterSheet& Sheet, const ECharacterStat Stat, const FText& Name)
	{
		return {Name, FormatStat(Stat, Sheet[Stat]), FMath::IsNearlyZero(Sheet[Stat])};
	}

	FCharacterSheetRow MakeHealthRow(const FHudHealth& Health)
	{
		return {LOCTEXT("Health", "Health"), FText::FromString(FString::Printf(TEXT("%d / %d"),
			FMath::CeilToInt(Health.Health), FMath::CeilToInt(Health.Max))), Health.Max <= 0.f};
	}
}

FText CharacterSheetRows::FormatStat(const ECharacterStat Stat, const float Value)
{
	const int32 Rounded = FMath::RoundToInt(Value);
	if (Stat == ECharacterStat::Armor)
	{
		const int32 Reduction = FMath::RoundToInt(100.f * CharacterStats::ArmorReduction(Value));
		return FText::FromString(Reduction > 0 ? FString::Printf(TEXT("%d (-%d%% dmg)"), Rounded, Reduction) : FString::FromInt(Rounded));
	}
	const int32 Shown = IsReduction(Stat) ? -Rounded : Rounded;
	return FText::FromString(Shown == 0 ? FString(TEXT("0%")) : FString::Printf(TEXT("%+d%%"), Shown));
}

TArray<FCharacterSheetGroup> CharacterSheetRows::Build(const FCharacterSheet& Sheet)
{
	using enum ECharacterStat;
	return {
		{LOCTEXT("General", "General"), {
			MakeHealthRow(Sheet.Health),
			MakeRow(Sheet, Armor, LOCTEXT("Armor", "Armor")),
			MakeRow(Sheet, CritDamage, LOCTEXT("CritDamage", "Crit damage"))}},
		{LOCTEXT("Weapon", "Weapon"), {
			MakeRow(Sheet, WeaponDamage, LOCTEXT("Damage", "Damage")),
			MakeRow(Sheet, FireRate, LOCTEXT("FireRate", "Fire rate")),
			MakeRow(Sheet, CritChance, LOCTEXT("CritChance", "Crit chance")),
			MakeRow(Sheet, Accuracy, LOCTEXT("Accuracy", "Accuracy"))}},
		{LOCTEXT("Grenade", "Grenade"), {
			MakeRow(Sheet, GrenadeDamage, LOCTEXT("Damage", "Damage")),
			MakeRow(Sheet, GrenadeRadius, LOCTEXT("Radius", "Radius")),
			MakeRow(Sheet, GrenadeCooldown, LOCTEXT("Cooldown", "Cooldown"))}},
		{LOCTEXT("Shield", "Shield"), {
			MakeRow(Sheet, ShieldStrength, LOCTEXT("Strength", "Strength")),
			MakeRow(Sheet, ShieldDuration, LOCTEXT("Duration", "Duration")),
			MakeRow(Sheet, ShieldCooldown, LOCTEXT("Cooldown", "Cooldown"))}},
	};
}

#undef LOCTEXT_NAMESPACE
