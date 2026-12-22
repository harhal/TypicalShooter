// What the balance lab's window shows (BalanceLab R0c-R0e): setups in the same fight, the player's aim and the resulting
// curves. No widgets.

#pragma once

#include "BalanceLab/BalanceCurve.h"
#include "BalanceLab/BalancePreset.h"
#include "BalanceLab/BalanceSetup.h"
#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"

/** One line of the chart. */
struct TYPICALSHOOTEREDITOR_API FBalanceLabSetup
{
	FText Name;
	/** Its colour, kept while the setup is shown: 0 = the edited one. */
	int32 Slot = 0;

	FBalanceSetupStats Stats;
	float PlayerHealth = 100.f;
	bool bUseGrenade = true;
	bool bUseShield = true;

	/** Damage of the fight by enemy level. */
	TArray<FBalanceCurvePoint> Curve;
	FBalanceLimit Limit;

	/** The limit in words. */
	FText GetSummary() const;
};

class TYPICALSHOOTEREDITOR_API FBalanceLabModel
{
public:
	static constexpr int32 MinLevel = 1;
	static constexpr int32 MaxLevel = 50;
	/** With the edited one: more lines can't be told apart by colour. */
	static constexpr int32 MaxSetups = 3;

	/** Starts with the player's starting items against two waves of shooters. */
	FBalanceLabModel();

	/** Chance of a projectile of the player to hit, 0-1. */
	void SetAccuracy(float Accuracy);
	float GetAccuracy() const { return Params.PlayerAccuracy; }

	/** Share of the hits that land in the head, 0-1. */
	void SetHeadShare(float HeadShare);
	float GetHeadShare() const { return Params.HeadShare; }

	/** Of the edited setup. */
	void SetUseGrenade(bool bUse);
	void SetUseShield(bool bUse);

	/** The edited setup and the fight of all setups; call Recalculate after editing it. */
	UBalancePreset& GetPreset() const { return *Preset; }
	void Recalculate();

	/** Keeps the edited setup as it is now to compare with; the fight and the aim stay common. */
	void Remember();
	bool CanRemember() const { return Remembered.Num() + 1 < MaxSetups; }
	/** Index in GetRemembered. */
	void Forget(int32 Index);

	const FBalanceLabSetup& GetCurrent() const { return Current; }
	const TArray<FBalanceLabSetup>& GetRemembered() const { return Remembered; }

	/** The curves are new. */
	FSimpleMulticastDelegate& GetChangedDelegate() { return ChangedDelegate; }

private:
	void RunFights();

	TStrongObjectPtr<UBalancePreset> Preset;
	FBalanceEncounterParams Params;
	FBalanceLabSetup Current;
	TArray<FBalanceLabSetup> Remembered;
	int32 NumEverRemembered = 0;
	FSimpleMulticastDelegate ChangedDelegate;
};
