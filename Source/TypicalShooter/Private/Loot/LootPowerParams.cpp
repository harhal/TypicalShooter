#include "Loot/LootPowerParams.h"

FAttackStatBonus FLootAttackStatRange::Roll(FRandomStream& Stream, const float LevelMultiplier) const
{
	FAttackStatBonus Bonus;
	Bonus.Attribute = Attribute;
	Bonus.Value = Value.Roll(Stream, LevelMultiplier);
	return Bonus;
}

FCharacterStatBonus FLootStatRange::Roll(FRandomStream& Stream, const float LevelMultiplier) const
{
	FCharacterStatBonus Bonus;
	Bonus.Stat = Stat;
	Bonus.Value = Value.Roll(Stream, LevelMultiplier);
	return Bonus;
}

FPowerSourceParams FLootSourceParams::Roll(FRandomStream& Stream, const float LevelMultiplier) const
{
	FPowerSourceParams Params;
	Params.Power = Power.Roll(Stream, LevelMultiplier);
	Params.Capacity = Capacity.Roll(Stream, LevelMultiplier);
	Params.Refill = Refill;
	Params.RefillTime = RefillTime.Roll(Stream, LevelMultiplier);
	return Params;
}

FPowerReceiverParams FLootReceiverParams::Roll(FRandomStream& Stream, const float LevelMultiplier) const
{
	FPowerReceiverParams Params;
	Params.Type = Type;
	Params.Ability = Ability;
	Params.Grenade = Grenade;
	Params.Shield = Shield;
	Params.RequiredPower = RequiredPower.Roll(Stream, LevelMultiplier);
	for (const FLootAttackStatRange& Stat : BaseStats)
	{
		Params.BaseStats.Add(Stat.Roll(Stream, LevelMultiplier));
	}
	return Params;
}
