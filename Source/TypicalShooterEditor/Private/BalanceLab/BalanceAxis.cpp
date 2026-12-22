#include "BalanceLab/BalanceAxis.h"

#include "Enemies/EnemyWaveSpawner.h"

#define LOCTEXT_NAMESPACE "BalanceLab"

float FBalanceAxisInfo::GetHeld(const float Crossing) const
{
	const float Steps = (Crossing - From) / Step;
	const int32 Point = bEasier ? FMath::CeilToInt32(Steps - KINDA_SMALL_NUMBER) : FMath::FloorToInt32(Steps + KINDA_SMALL_NUMBER);
	return GetX(FMath::Clamp(Point, 0, GetNumPoints() - 1));
}

FText FBalanceAxisInfo::Format(const float X) const
{
	return bPercent ? FText::AsPercent(X) : FText::AsNumber(FMath::RoundToInt32(X));
}

FBalanceAxisInfo BalanceAxes::Get(const EBalanceAxis Axis)
{
	// Levels one by one: between two points a jump (an extra attack token) would put the limit a level too high.
	switch (Axis)
	{
	case EBalanceAxis::EnemyCount:
		return { LOCTEXT("EnemyCount", "Enemies in a wave"), 1.f, 12.f, 1.f, 1.f };
	case EBalanceAxis::LootLevel:
		return { LOCTEXT("LootLevel", "Loot level"), 1.f, 50.f, 1.f, 10.f, true };
	case EBalanceAxis::BothLevels:
		return { LOCTEXT("BothLevels", "Enemy and loot level"), 1.f, 50.f, 1.f, 10.f };
	case EBalanceAxis::LootLag:
		return { LOCTEXT("LootLag", "Levels the loot is behind"), 0.f, 30.f, 1.f, 5.f };
	case EBalanceAxis::Accuracy:
		// Without a hit the fight never ends.
		return { LOCTEXT("AccuracyAxis", "Accuracy"), 0.1f, 1.f, 0.05f, 0.1f, true, true };
	case EBalanceAxis::EnemyAccuracy:
		return { LOCTEXT("EnemyAccuracyAxis", "Enemy accuracy"), 0.f, 1.f, 0.05f, 0.1f, false, true };
	default:
		return { LOCTEXT("EnemyLevel", "Enemy level"), 1.f, 50.f, 1.f, 10.f };
	}
}

FText BalanceAxes::GetName(const EBalanceMeasure Measure)
{
	switch (Measure)
	{
	case EBalanceMeasure::BodyShotsToKill:
		return LOCTEXT("BodyShots", "Body shots to kill the first enemy");
	case EBalanceMeasure::HeadShotsToKill:
		return LOCTEXT("HeadShots", "Headshots to kill the first enemy");
	case EBalanceMeasure::TimeToKill:
		return LOCTEXT("TimeToKill", "Seconds to kill the first enemy, body shots");
	case EBalanceMeasure::TimeToDeath:
		return LOCTEXT("TimeToDeath", "Seconds the player lives without shooting back");
	default:
		return LOCTEXT("Damage", "Damage the player takes in the whole fight");
	}
}

FText BalanceAxes::FormatValue(const float Value)
{
	return FText::AsNumber(Value, &FNumberFormattingOptions().SetUseGrouping(false).SetMaximumFractionalDigits(1));
}

FEnemyWave BalanceAxes::Resize(const FEnemyWave& Wave, const int32 Count)
{
	FEnemyWave Result = Wave;
	int32 Total = 0;
	for (FEnemyWaveEntry& Entry : Result.Enemies)
	{
		Total += Entry.Count;
		Entry.Count = 0;
	}
	for (int32 Added = 1; Added <= Count && Total > 0; ++Added)
	{
		// The entry furthest behind its share.
		int32 Behind = 0;
		float MostMissing = -UE_BIG_NUMBER;
		for (int32 Index = 0; Index < Wave.Enemies.Num(); ++Index)
		{
			const float Missing = static_cast<float>(Wave.Enemies[Index].Count) * Added / Total - Result.Enemies[Index].Count;
			if (Missing > MostMissing + KINDA_SMALL_NUMBER)
			{
				MostMissing = Missing;
				Behind = Index;
			}
		}
		++Result.Enemies[Behind].Count;
	}
	return Result;
}

#undef LOCTEXT_NAMESPACE
