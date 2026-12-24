#include "BalanceLab/BalanceAxis.h"

#include "BalanceLab/BalanceLabSettings.h"
#include "Enemies/EnemyWaveSpawner.h"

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
	return UBalanceLabSettings::Get().Axes.FindRef(Axis);
}

FText BalanceAxes::GetName(const EBalanceMeasure Measure)
{
	return UBalanceLabSettings::Get().MeasureNames.FindRef(Measure);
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
