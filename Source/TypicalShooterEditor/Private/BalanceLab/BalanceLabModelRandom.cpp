// Random and loaded setups of the balance lab's model (BalanceLab R13-R16, R24).

#include "Async/ParallelFor.h"
#include "BalanceLab/BalanceEnemy.h"
#include "BalanceLab/BalanceItemWeapon.h"
#include "BalanceLab/BalanceLabModel.h"
#include "BalanceLab/BalanceLabSettings.h"

namespace BalanceLabModelRandomPrivate
{
	/** Value of the setup at Share of the sorted ones; "never" sorts last. */
	TOptional<float> GetQuantile(const TArray<float>& Sorted, const float Share)
	{
		const float Value = Sorted[FMath::Clamp(FMath::RoundToInt32(Share * (Sorted.Num() - 1)), 0, Sorted.Num() - 1)];
		return Value < UE_BIG_NUMBER ? Value : TOptional<float>();
	}
}

void FBalanceLabModel::LoadPreset(const UBalancePreset& Preset)
{
	UBalancePreset* Copy = DuplicateObject<UBalancePreset>(&Preset, GetTransientPackage());
	Copy->ClearFlags(RF_Public | RF_Standalone);
	Copy->SetFlags(RF_Transactional);
	Current.Preset.Reset(Copy);
	RandomSetups.Reset();
	Recalculate();
}

void FBalanceLabModel::ResetRandomSetups()
{
	RandomSetups.Reset();
	if (bShowSpread)
	{
		RunFights();
	}
}

void FBalanceLabModel::RollSetup()
{
	if (Randomizer->LootTable)
	{
		BalanceRandomizer::RollInto(*Current.Preset, *Randomizer->LootTable, Randomizer->NumItems, Randomizer->Seed);
		++Randomizer->Seed;
		RandomSetups.Reset();
		Recalculate();
	}
}

void FBalanceLabModel::SetShowSpread(const bool bShow)
{
	if (bShow != bShowSpread)
	{
		bShowSpread = bShow;
		RunFights();
	}
}

void FBalanceLabModel::MakeRandomSetups(const TArray<int32>& LootLevels)
{
	struct FJob
	{
		int32 LootLevel = 1;
		int32 Index = 0;
		TArray<FBalanceSetupItem> Items;
	};
	TArray<FJob> Jobs;
	for (const int32 LootLevel : LootLevels)
	{
		if (RandomSetups.Contains(LootLevel))
		{
			continue;
		}
		RandomSetups.Add(LootLevel).SetNum(Randomizer->NumSetups);
		for (int32 Index = 0; Index < Randomizer->NumSetups; ++Index)
		{
			// The same setups on every level, only their numbers grow.
			const TArray<FBalancePresetItem> Rolled = BalanceRandomizer::RollItems(*Randomizer->LootTable, LootLevel, Randomizer->NumItems, Randomizer->Seed + Index);
			Jobs.Add({ LootLevel, Index, BalanceRandomizer::Gather(*Current.Preset, Rolled, LootLevel) });
		}
	}
	const int32 GridRadius = Current.Preset->GridRadius;
	BalanceItemWeapon::GetLayout(); // read here, the setups are resolved on all cores
	ParallelFor(Jobs.Num(), [this, &Jobs, GridRadius](const int32 Index)
	{
		FJob& Job = Jobs[Index];
		RandomSetups[Job.LootLevel][Job.Index] = BalanceSetup::Resolve(BalanceRandomizer::Arrange(MoveTemp(Job.Items), GridRadius, Randomizer->Seed + Job.Index));
	});
}

void FBalanceLabModel::UpdateSpread(const TArray<FPoint>& Points)
{
	using namespace BalanceLabModelRandomPrivate;
	Spread.Reset();
	if (!bShowSpread || !Randomizer->LootTable || Points.IsEmpty())
	{
		return;
	}
	const int32 Step = FMath::Max(FMath::DivideAndRoundUp(Points.Num() - 1, UBalanceLabSettings::Get().SpreadPoints), 1);
	TArray<const FPoint*> Shown;
	TArray<int32> LootLevels;
	for (int32 Index = 0; Index < Points.Num(); Index = Index == Points.Num() - 1 ? Points.Num() : FMath::Min(Index + Step, Points.Num() - 1))
	{
		Shown.Add(&Points[Index]);
		LootLevels.Add(Points[Index].LootLevel > 0 ? Points[Index].LootLevel : Current.Preset->LootLevel);
	}
	MakeRandomSetups(LootLevels);
	const int32 NumSetups = Randomizer->NumSetups;
	TArray<float> Values;
	Values.SetNum(Shown.Num() * NumSetups);
	ParallelFor(Values.Num(), [this, &Values, &Shown, &LootLevels, NumSetups](const int32 Index)
	{
		const int32 Point = Index / NumSetups;
		FBalanceEncounterResult Fight;
		Values[Index] = MeasurePoint(*Shown[Point], RandomSetups[LootLevels[Point]][Index % NumSetups], Current, Fight).Get(UE_BIG_NUMBER);
	});
	const float Tail = UBalanceLabSettings::Get().TailShare;
	for (int32 Point = 0; Point < Shown.Num(); ++Point)
	{
		TArray<float> Sorted(MakeArrayView(Values).Mid(Point * NumSetups, NumSetups));
		Sorted.Sort();
		Spread.Add({ Shown[Point]->X, GetQuantile(Sorted, Tail), GetQuantile(Sorted, 1.f / 2.f), GetQuantile(Sorted, 1.f - Tail) });
	}
}
