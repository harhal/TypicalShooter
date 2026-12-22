#include "BalanceLab/BalanceLabModel.h"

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
	Recalculate();
}

void FBalanceLabModel::SetAccuracy(const float Accuracy)
{
	const float Value = FMath::Clamp(Accuracy, 0.f, 1.f);
	if (Value != Params.PlayerAccuracy)
	{
		Params.PlayerAccuracy = Value;
		Recalculate();
	}
}

void FBalanceLabModel::SetHeadShare(const float HeadShare)
{
	const float Value = FMath::Clamp(HeadShare, 0.f, 1.f);
	if (Value != Params.HeadShare)
	{
		Params.HeadShare = Value;
		Recalculate();
	}
}

void FBalanceLabModel::Recalculate()
{
	Params.PlayerHealth = Preset->GetPlayerHealth();
	const FBalanceSetupStats Setup = BalanceSetup::Resolve(Preset->MakeItems(Preset->LootLevel));
	Curve = BalanceCurves::Sweep(MinLevel, MaxLevel, BalanceLabModelPrivate::LevelStep, [this, &Setup](const float Level)
	{
		// Rolled per level: an encounter's waves grow with it.
		return BalanceEncounters::Run(Preset->MakeEncounter(FMath::RoundToInt32(Level)), Setup, Params);
	});
	Limit = BalanceCurves::FindLimit(Curve, Params.PlayerHealth);
	ChangedDelegate.Broadcast();
}

FText FBalanceLabModel::GetSummary() const
{
	if (Limit.bLosesAtStart)
	{
		return FText::Format(LOCTEXT("LosesAtStart", "Loses already at enemy level {0}"), MinLevel);
	}
	if (Limit.Crossing.IsSet())
	{
		return FText::Format(LOCTEXT("HoldsUpTo", "Holds up to enemy level {0}"), FMath::FloorToInt32(*Limit.Crossing));
	}
	return FText::Format(LOCTEXT("HoldsToTheEnd", "Holds through enemy level {0}"), MaxLevel);
}

#undef LOCTEXT_NAMESPACE
