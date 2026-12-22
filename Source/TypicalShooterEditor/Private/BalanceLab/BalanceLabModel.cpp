#include "BalanceLab/BalanceLabModel.h"

#include "Async/ParallelFor.h"
#include "BalanceLab/BalanceEnemy.h"
#include "BalanceLab/BalanceKill.h"
#include "BalanceLab/BalanceSurvival.h"
#include "Enemies/EnemyCharacter.h"
#include "Loot/LootTable.h"
#include "TypicalShooterCharacter.h"

#define LOCTEXT_NAMESPACE "BalanceLab"

namespace BalanceLabModelPrivate
{
	/** The first fight on screen; everything in it can be edited. */
	const TCHAR* CharacterPath = TEXT("/Game/Characters/Blueprints/Common/Common/Common/BP_FirstPersonCharacter.BP_FirstPersonCharacter_C");
	const TCHAR* EnemyPath = TEXT("/Game/Enemies/Blueprints/Common/Common/Common/BP_Enemy.BP_Enemy_C");
	const TCHAR* LootTablePath = TEXT("/Game/Items/LootTables/Common/Common/Common/DA_LootTable_TestCrate.DA_LootTable_TestCrate");
	constexpr int32 NumWaves = 2;
	constexpr int32 EnemiesPerWave = 3;
	constexpr int32 EnemyLevel = 10;

	FText FormatValue(const TOptional<float>& Value)
	{
		return Value.IsSet() ? BalanceAxes::FormatValue(*Value) : LOCTEXT("Never", "never");
	}

	FText SummarizeLimit(const FBalanceLimit& Limit, const FBalanceAxisInfo& Axis)
	{
		if (Limit.bLosesAtStart)
		{
			return Axis.bEasier ? FText::Format(LOCTEXT("LosesAtEnd", "loses even at {0} {1}"), Axis.Name, Axis.Format(Axis.To))
				: FText::Format(LOCTEXT("LosesAtStart", "loses already at {0} {1}"), Axis.Name, Axis.Format(Axis.From));
		}
		if (Limit.Crossing.IsSet())
		{
			const FText Held = Axis.Format(Axis.GetHeld(*Limit.Crossing));
			return Axis.bEasier ? FText::Format(LOCTEXT("Needs", "needs {0} {1}"), Axis.Name, Held)
				: FText::Format(LOCTEXT("HoldsUpTo", "holds up to {0} {1}"), Axis.Name, Held);
		}
		return FText::Format(LOCTEXT("HoldsEverywhere", "holds from {0} {1} to {2}"), Axis.Name, Axis.Format(Axis.From), Axis.Format(Axis.To));
	}
}

FBalanceLabModel::FBalanceLabModel()
{
	using namespace BalanceLabModelPrivate;
	UBalancePreset* Preset = NewObject<UBalancePreset>(GetTransientPackage(), NAME_None, RF_Transactional);
	Preset->Character = LoadClass<ATypicalShooterCharacter>(nullptr, CharacterPath);
	Preset->bUseStartingItems = true;
	Preset->EnemyLevel = EnemyLevel;
	for (int32 Wave = 0; Wave < NumWaves; ++Wave)
	{
		FEnemyWaveEntry& Entry = Preset->Waves.AddDefaulted_GetRef().Enemies.AddDefaulted_GetRef();
		Entry.EnemyClass = LoadClass<AEnemyCharacter>(nullptr, EnemyPath);
		Entry.Count = EnemiesPerWave;
	}
	Current.Name = LOCTEXT("Current", "Current");
	Current.Preset.Reset(Preset);
	Randomizer.Reset(NewObject<UBalanceRandomizerSettings>(GetTransientPackage(), NAME_None, RF_Transactional));
	Randomizer->LootTable = LoadObject<ULootTable>(nullptr, LootTablePath);
	EnemyClasses = BalanceKillTable::FindEnemyClasses();
	Recalculate();
}

void FBalanceLabModel::SetShare(float& Share, const float Value)
{
	const float Clamped = FMath::Clamp(Value, 0.f, 1.f);
	if (Clamped != Share)
	{
		Share = Clamped;
		RunFights();
	}
}

void FBalanceLabModel::SetGrenadeTargets(const int32 Count)
{
	if (Count != Params.GrenadeTargets && Count > 0)
	{
		Params.GrenadeTargets = Count;
		RunFights();
	}
}

void FBalanceLabModel::SetUseGrenade(const bool bUse)
{
	if (bUse != Current.bUseGrenade)
	{
		Current.bUseGrenade = bUse;
		RunFights();
	}
}

void FBalanceLabModel::SetUseShield(const bool bUse)
{
	if (bUse != Current.bUseShield)
	{
		Current.bUseShield = bUse;
		RunFights();
	}
}

void FBalanceLabModel::SetAxis(const EBalanceAxis InAxis)
{
	if (InAxis != Axis)
	{
		Axis = InAxis;
		RunFights();
	}
}

void FBalanceLabModel::SetMeasure(const EBalanceMeasure InMeasure)
{
	if (InMeasure != Measure)
	{
		Measure = InMeasure;
		RunFights();
	}
}

void FBalanceLabModel::Remember()
{
	if (!CanRemember())
	{
		return;
	}
	FBalanceLabSetup Setup = Current;
	Setup.Preset.Reset(DuplicateObject<UBalancePreset>(Current.Preset.Get(), GetTransientPackage()));
	++NumEverRemembered;
	const FText& Note = Current.Preset->Note;
	Setup.Name = Note.IsEmptyOrWhitespace() ? FText::Format(LOCTEXT("Remembered", "Remembered {0}"), NumEverRemembered) : Note;
	// The first colour no other line has.
	Setup.Slot = 1;
	while (Remembered.ContainsByPredicate([&Setup](const FBalanceLabSetup& Other) { return Other.Slot == Setup.Slot; }))
	{
		++Setup.Slot;
	}
	Remembered.Add(MoveTemp(Setup));
	ChangedDelegate.Broadcast();
}

void FBalanceLabModel::Forget(const int32 Index)
{
	if (Remembered.IsValidIndex(Index))
	{
		Remembered.RemoveAt(Index);
		ChangedDelegate.Broadcast();
	}
}

FBalanceLabModel::FPoint FBalanceLabModel::MakePoint(const float X) const
{
	const UBalancePreset& Preset = *Current.Preset;
	const int32 Whole = FMath::RoundToInt32(X);
	const int32 Level = Axis == EBalanceAxis::EnemyLevel || Axis == EBalanceAxis::BothLevels ? Whole : Preset.EnemyLevel;
	// An encounter's waves are rolled per level: they grow with it.
	FBalanceEncounter Encounter = Preset.MakeEncounter(Level);
	if (Axis == EBalanceAxis::EnemyCount)
	{
		for (FEnemyWave& Wave : Encounter.Waves)
		{
			Wave = BalanceAxes::Resize(Wave, Whole);
		}
	}
	FPoint Point;
	Point.X = X;
	Point.Params = Params;
	Point.Params.PlayerAccuracy = Axis == EBalanceAxis::Accuracy ? X : Params.PlayerAccuracy;
	Point.Params.EnemyAccuracy = Axis == EBalanceAxis::EnemyAccuracy ? X : Params.EnemyAccuracy;
	Point.LootLevel = Axis == EBalanceAxis::LootLevel || Axis == EBalanceAxis::BothLevels ? Whole
		: Axis == EBalanceAxis::LootLag ? FMath::Max(Level - Whole, 1) : 0;
	Point.Waves = BalanceEncounters::ResolveWaves(Encounter);
	Point.WaveDelay = Encounter.WaveDelay;
	return Point;
}

TArray<FBalanceLabModel::FPoint> FBalanceLabModel::MakePoints() const
{
	const FBalanceAxisInfo Info = BalanceAxes::Get(Axis);
	TArray<FPoint> Points;
	for (int32 Index = 0; Index < Info.GetNumPoints(); ++Index)
	{
		Points.Add(MakePoint(Info.GetX(Index)));
	}
	return Points;
}

void FBalanceLabModel::Recalculate()
{
	UpdateKills();
	RunFights();
}

void FBalanceLabModel::RunFights()
{
	const TArray<FPoint> Points = MakePoints();
	TArray<FBalanceLabSetup*> Setups = { &Current };
	for (FBalanceLabSetup& Setup : Remembered)
	{
		Setups.Add(&Setup);
	}
	// Assets are read here, the fights themselves run on all cores.
	TArray<TMap<int32, FBalanceSetupStats>> StatsByLootLevel;
	for (FBalanceLabSetup* Setup : Setups)
	{
		TMap<int32, FBalanceSetupStats>& Stats = StatsByLootLevel.AddDefaulted_GetRef();
		for (const FPoint& Point : Points)
		{
			if (!Stats.Contains(Point.LootLevel))
			{
				Stats.Add(Point.LootLevel, BalanceSetup::Resolve(Setup->Preset->MakeItems(Point.LootLevel > 0 ? Point.LootLevel : Setup->Preset->LootLevel)));
			}
		}
		Setup->PlayerHealth = Setup->Preset->GetPlayerHealth();
		Setup->Curve.SetNum(Points.Num());
		Setup->Values.SetNum(Points.Num());
	}
	ParallelFor(Setups.Num() * Points.Num(), [this, &Setups, &Points, &StatsByLootLevel](const int32 Index)
	{
		const int32 Setup = Index / Points.Num();
		const FPoint& Point = Points[Index % Points.Num()];
		FBalanceCurvePoint& CurvePoint = Setups[Setup]->Curve[Index % Points.Num()];
		CurvePoint = { Point.X };
		Setups[Setup]->Values[Index % Points.Num()] = MeasurePoint(Point, StatsByLootLevel[Setup][Point.LootLevel], *Setups[Setup], CurvePoint.Result);
	});
	for (FBalanceLabSetup* Setup : Setups)
	{
		FinishCurve(*Setup);
	}
	UpdateSpread(Points);
	ChangedDelegate.Broadcast();
}

void FBalanceLabModel::UpdateKills()
{
	const UBalancePreset& Preset = *Current.Preset;
	Kills = BalanceKillTable::Make(EnemyClasses, Preset.EnemyLevel, BalanceSetup::Resolve(Preset.MakeItems(Preset.LootLevel)), Pellets);
}

void FBalanceLabModel::SetPellets(const int32 Count)
{
	if (Count != Pellets)
	{
		Pellets = FMath::Max(Count, 0);
		UpdateKills();
		ChangedDelegate.Broadcast();
	}
}

TOptional<float> FBalanceLabModel::MeasurePoint(const FPoint& Point, const FBalanceSetupStats& Stats, const FBalanceLabSetup& Setup,
	FBalanceEncounterResult& Fight) const
{
	if (Measure == EBalanceMeasure::Damage)
	{
		FBalanceEncounterParams FightParams = Point.Params;
		FightParams.PlayerHealth = Setup.PlayerHealth;
		FightParams.bUseGrenade = Setup.bUseGrenade;
		FightParams.bUseShield = Setup.bUseShield;
		Fight = BalanceEncounters::Run(Point.Waves, Point.WaveDelay, Stats, FightParams);
		return Fight.Damage;
	}
	if (Point.Waves.IsEmpty() || Point.Waves[0].IsEmpty())
	{
		return {};
	}
	const FBalanceEnemy& Enemy = Point.Waves[0][0];
	if (Measure == EBalanceMeasure::TimeToDeath)
	{
		FBalanceSurvivalParams SurvivalParams;
		SurvivalParams.PlayerHealth = Setup.PlayerHealth;
		SurvivalParams.EnemyAccuracy = Point.Params.EnemyAccuracy;
		SurvivalParams.bUseShield = Setup.bUseShield;
		return BalanceSurvival::GetPlayerDeath(Enemy, Point.Waves[0].Num(), Stats, SurvivalParams).Median;
	}
	if (Stats.Weapon.IsSet())
	{
		const int32 All = Stats.Weapon->NumProjectiles;
		const FBalanceShotHits Hits = FBalanceShotHits::Make(*Stats.Weapon, All, Measure == EBalanceMeasure::HeadShotsToKill ? All : 0);
		if (Measure == EBalanceMeasure::TimeToKill)
		{
			if (const TOptional<FBalanceTimeToKill> Time = BalanceKill::GetTime(*Stats.Weapon, Stats.Bonuses, Enemy, Hits))
			{
				return Time->Average;
			}
		}
		else if (const TOptional<FBalanceShotsToKill> Shots = BalanceKill::GetShots(*Stats.Weapon, Stats.Bonuses, Enemy, Hits))
		{
			return Shots->Average;
		}
	}
	return {};
}

void FBalanceLabModel::FinishCurve(FBalanceLabSetup& Setup) const
{
	using namespace BalanceLabModelPrivate;
	const FBalanceAxisInfo Info = BalanceAxes::Get(Axis);
	Setup.Limit = FBalanceLimit();
	if (Measure == EBalanceMeasure::Damage)
	{
		Setup.Limit = Info.bEasier ? BalanceCurves::FindLimitFromEnd(Setup.Curve, Setup.PlayerHealth)
			: BalanceCurves::FindLimit(Setup.Curve, Setup.PlayerHealth);
		Setup.Summary = SummarizeLimit(Setup.Limit, Info);
	}
	else
	{
		Setup.Summary = FText::Format(LOCTEXT("Ends", "{0} at {1}, {2} at {3}"), FormatValue(Setup.Values[0]), Info.Format(Info.From),
			FormatValue(Setup.Values.Last()), Info.Format(Info.To));
	}
}

#undef LOCTEXT_NAMESPACE
