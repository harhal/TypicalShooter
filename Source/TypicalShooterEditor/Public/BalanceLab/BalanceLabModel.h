// What the balance lab's window shows (BalanceLab R0c-R0e, R20-R23): setups in the same fight, the player's aim and the
// resulting curves. No widgets.

#pragma once

#include "BalanceLab/BalanceAxis.h"
#include "BalanceLab/BalanceCurve.h"
#include "BalanceLab/BalanceKillTable.h"
#include "BalanceLab/BalancePreset.h"
#include "BalanceLab/BalanceRandomizer.h"
#include "BalanceLab/BalanceSetup.h"
#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"

/** One line of the chart. */
struct FBalanceLabSetup
{
	FText Name;
	/** Its colour, kept while the setup is shown: 0 = the edited one. */
	int32 Slot = 0;

	/** The items: rolled anew for every loot level. Its fight is not used. */
	TStrongObjectPtr<UBalancePreset> Preset;
	float PlayerHealth = 100.f;
	bool bUseGrenade = true;
	bool bUseShield = true;

	/** Along the axis; the fights are run only for the damage. */
	TArray<FBalanceCurvePoint> Curve;
	/** What the chart shows, parallel to Curve; unset = never (cannot kill, does not die). */
	TArray<TOptional<float>> Values;
	/** Of the damage. */
	FBalanceLimit Limit;
	/** The limit, or the ends of the curve, in words. */
	FText Summary;
};

/** Values of random setups at a point of the axis; unset = never. */
struct FBalanceSpreadPoint
{
	float X = 0.f;
	/** 1 setup of 10 is below. */
	TOptional<float> Low;
	TOptional<float> Median;
	/** 1 setup of 10 is above. */
	TOptional<float> High;
};

class TYPICALSHOOTEREDITOR_API FBalanceLabModel
{
public:
	/** With the edited one: more lines can't be told apart by colour. */
	static constexpr int32 MaxSetups = 3;

	/** Starts with the player's starting items against two waves of shooters. */
	FBalanceLabModel();

	/** Chance of a projectile of the player to hit, 0-1. */
	void SetAccuracy(const float Value) { SetShare(Params.PlayerAccuracy, Value); }
	float GetAccuracy() const { return Params.PlayerAccuracy; }

	/** Share of the hits that land in the head, 0-1. */
	void SetHeadShare(const float Value) { SetShare(Params.HeadShare, Value); }
	float GetHeadShare() const { return Params.HeadShare; }

	/** Share of the enemies' hits that reach the player, 0-1. */
	void SetEnemyAccuracy(const float Value) { SetShare(Params.EnemyAccuracy, Value); }
	float GetEnemyAccuracy() const { return Params.EnemyAccuracy; }

	/** Enemies one grenade catches. */
	void SetGrenadeTargets(int32 Count);
	int32 GetGrenadeTargets() const { return Params.GrenadeTargets; }

	/** Of the edited setup. */
	void SetUseGrenade(bool bUse);
	void SetUseShield(bool bUse);

	void SetAxis(EBalanceAxis InAxis);
	EBalanceAxis GetAxis() const { return Axis; }
	void SetMeasure(EBalanceMeasure InMeasure);
	EBalanceMeasure GetMeasure() const { return Measure; }

	/** The edited setup and the fight of all setups; call Recalculate after editing it. */
	UBalancePreset& GetPreset() const { return *Current.Preset; }
	void Recalculate();

	/** Edits a copy of Preset from now on, its fight included. */
	void LoadPreset(const UBalancePreset& Preset);

	/** How random setups are made; call ResetRandomSetups after editing it. */
	UBalanceRandomizerSettings& GetRandomizer() const { return *Randomizer; }
	void ResetRandomSetups();
	/** Replaces the items of the edited setup by random ones at its loot level, the next ones on every call. */
	void RollSetup();
	/** Random setups in the same fight, over a few points of the axis (R24). */
	void SetShowSpread(bool bShow);
	bool IsSpreadShown() const { return bShowSpread; }
	const TArray<FBalanceSpreadPoint>& GetSpread() const { return Spread; }

	/** Keeps the edited setup as it is now to compare with; the fight and the aim stay common. */
	void Remember();
	bool CanRemember() const { return Remembered.Num() + 1 < MaxSetups; }
	/** Index in GetRemembered. */
	void Forget(int32 Index);

	const FBalanceLabSetup& GetCurrent() const { return Current; }
	const TArray<FBalanceLabSetup>& GetRemembered() const { return Remembered; }

	/** Of the edited setup against every enemy class at the preset's enemy level. */
	const TArray<FBalanceKillRow>& GetKills() const { return Kills; }
	/** Projectiles of a shot that hit in the table, 0 = all. */
	void SetPellets(int32 Count);
	int32 GetPellets() const { return Pellets; }

	/** The curves or the table are new. */
	FSimpleMulticastDelegate& GetChangedDelegate() { return ChangedDelegate; }

private:
	/** The fight at a point of the axis. */
	struct FPoint
	{
		float X = 0.f;
		int32 LootLevel = 1;
		FBalanceEncounterParams Params;
		TArray<TArray<FBalanceEnemy>> Waves;
		float WaveDelay = 0.f;
	};

	void SetShare(float& Share, float Value);
	void RunFights();
	/** Reads assets: game thread only. */
	FPoint MakePoint(float X) const;
	TArray<FPoint> MakePoints() const;
	/** Runs on any thread. */
	TOptional<float> MeasurePoint(const FPoint& Point, const FBalanceSetupStats& Stats, const FBalanceLabSetup& Setup, FBalanceEncounterResult& Fight) const;
	void UpdateSpread(const TArray<FPoint>& Points);
	/** Makes the random setups of these loot levels that are not made yet. */
	void MakeRandomSetups(const TArray<int32>& LootLevels);
	void FinishCurve(FBalanceLabSetup& Setup) const;
	void UpdateKills();

	FBalanceEncounterParams Params;
	EBalanceAxis Axis = EBalanceAxis::EnemyLevel;
	EBalanceMeasure Measure = EBalanceMeasure::Damage;
	FBalanceLabSetup Current;
	TArray<FBalanceLabSetup> Remembered;
	int32 NumEverRemembered = 0;
	TArray<TSubclassOf<AEnemyCharacter>> EnemyClasses;
	TArray<FBalanceKillRow> Kills;
	int32 Pellets = 0;
	TStrongObjectPtr<UBalanceRandomizerSettings> Randomizer;
	/** By loot level. */
	TMap<int32, TArray<FBalanceSetupStats>> RandomSetups;
	TArray<FBalanceSpreadPoint> Spread;
	bool bShowSpread = false;
	FSimpleMulticastDelegate ChangedDelegate;
};
