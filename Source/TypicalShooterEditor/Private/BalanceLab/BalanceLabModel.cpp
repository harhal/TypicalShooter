#include "BalanceLab/BalanceLabModel.h"

#include "Async/ParallelFor.h"
#include "BalanceLab/BalanceEnemy.h"
#include "Enemies/EnemyCharacter.h"
#include "TypicalShooterCharacter.h"

#define LOCTEXT_NAMESPACE "BalanceLab"

namespace BalanceLabModelPrivate
{
	/** The first fight on screen; everything in it can be edited. */
	const TCHAR* CharacterPath = TEXT("/Game/Characters/Blueprints/Common/Common/Common/BP_FirstPersonCharacter.BP_FirstPersonCharacter_C");
	const TCHAR* EnemyPath = TEXT("/Game/Enemies/Blueprints/Common/Common/Common/BP_Enemy.BP_Enemy_C");
	constexpr int32 NumWaves = 2;
	constexpr int32 EnemiesPerWave = 3;
	/** Every level: between two points a jump (an extra attack token) would put the limit a level too high. */
	constexpr int32 LevelStep = 1;
}

FBalanceLabModel::FBalanceLabModel()
	: Preset(NewObject<UBalancePreset>(GetTransientPackage(), NAME_None, RF_Transactional))
{
	using namespace BalanceLabModelPrivate;
	Preset->Character = LoadClass<ATypicalShooterCharacter>(nullptr, CharacterPath);
	Preset->bUseStartingItems = true;
	for (int32 Wave = 0; Wave < NumWaves; ++Wave)
	{
		FEnemyWaveEntry& Entry = Preset->Waves.AddDefaulted_GetRef().Enemies.AddDefaulted_GetRef();
		Entry.EnemyClass = LoadClass<AEnemyCharacter>(nullptr, EnemyPath);
		Entry.Count = EnemiesPerWave;
	}
	Current.Name = LOCTEXT("Current", "Current");
	Recalculate();
}

void FBalanceLabModel::SetAccuracy(const float Accuracy)
{
	const float Value = FMath::Clamp(Accuracy, 0.f, 1.f);
	if (Value != Params.PlayerAccuracy)
	{
		Params.PlayerAccuracy = Value;
		RunFights();
	}
}

void FBalanceLabModel::SetHeadShare(const float HeadShare)
{
	const float Value = FMath::Clamp(HeadShare, 0.f, 1.f);
	if (Value != Params.HeadShare)
	{
		Params.HeadShare = Value;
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

void FBalanceLabModel::Remember()
{
	if (!CanRemember())
	{
		return;
	}
	FBalanceLabSetup Setup = Current;
	++NumEverRemembered;
	Setup.Name = Preset->Note.IsEmptyOrWhitespace() ? FText::Format(LOCTEXT("Remembered", "Remembered {0}"), NumEverRemembered) : Preset->Note;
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

void FBalanceLabModel::Recalculate()
{
	Current.PlayerHealth = Preset->GetPlayerHealth();
	Current.Stats = BalanceSetup::Resolve(Preset->MakeItems(Preset->LootLevel));
	RunFights();
}

void FBalanceLabModel::RunFights()
{
	constexpr int32 NumLevels = MaxLevel - MinLevel + 1;
	// Assets are read here, the fights themselves run on all cores.
	TArray<TArray<TArray<FBalanceEnemy>>> Waves;
	float WaveDelay = 0.f;
	for (int32 Level = MinLevel; Level <= MaxLevel; ++Level)
	{
		// Rolled per level: an encounter's waves grow with it.
		const FBalanceEncounter Encounter = Preset->MakeEncounter(Level);
		WaveDelay = Encounter.WaveDelay;
		Waves.Add(BalanceEncounters::ResolveWaves(Encounter));
	}
	TArray<FBalanceLabSetup*> Setups = { &Current };
	for (FBalanceLabSetup& Setup : Remembered)
	{
		Setups.Add(&Setup);
	}
	for (FBalanceLabSetup* Setup : Setups)
	{
		Setup->Curve.SetNum(NumLevels);
	}
	ParallelFor(Setups.Num() * NumLevels, [this, &Setups, &Waves, WaveDelay](const int32 Index)
	{
		FBalanceLabSetup& Setup = *Setups[Index / NumLevels];
		const int32 Level = Index % NumLevels;
		FBalanceEncounterParams SetupParams = Params;
		SetupParams.PlayerHealth = Setup.PlayerHealth;
		SetupParams.bUseGrenade = Setup.bUseGrenade;
		SetupParams.bUseShield = Setup.bUseShield;
		Setup.Curve[Level] = { static_cast<float>(MinLevel + Level), BalanceEncounters::Run(Waves[Level], WaveDelay, Setup.Stats, SetupParams) };
	});
	for (FBalanceLabSetup* Setup : Setups)
	{
		Setup->Limit = BalanceCurves::FindLimit(Setup->Curve, Setup->PlayerHealth);
	}
	ChangedDelegate.Broadcast();
}

FText FBalanceLabSetup::GetSummary() const
{
	if (Limit.bLosesAtStart)
	{
		return FText::Format(LOCTEXT("LosesAtStart", "Loses already at enemy level {0}"), FBalanceLabModel::MinLevel);
	}
	if (Limit.Crossing.IsSet())
	{
		return FText::Format(LOCTEXT("HoldsUpTo", "Holds up to enemy level {0}"), FMath::FloorToInt32(*Limit.Crossing));
	}
	return FText::Format(LOCTEXT("HoldsToTheEnd", "Holds through enemy level {0}"), FBalanceLabModel::MaxLevel);
}

#undef LOCTEXT_NAMESPACE
