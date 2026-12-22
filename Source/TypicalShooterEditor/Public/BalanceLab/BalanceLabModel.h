// What the balance lab's window shows (BalanceLab R0c): a setup in a fight, the player's aim and the resulting curve. No widgets.

#pragma once

#include "BalanceLab/BalanceCurve.h"
#include "BalanceLab/BalancePreset.h"
#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"

class TYPICALSHOOTEREDITOR_API FBalanceLabModel
{
public:
	static constexpr int32 MinLevel = 1;
	static constexpr int32 MaxLevel = 50;

	/** Starts with the player's starting items against two waves of shooters. */
	FBalanceLabModel();

	/** Chance of a projectile of the player to hit, 0-1. */
	void SetAccuracy(float Accuracy);
	float GetAccuracy() const { return Params.PlayerAccuracy; }

	/** Share of the hits that land in the head, 0-1. */
	void SetHeadShare(float HeadShare);
	float GetHeadShare() const { return Params.HeadShare; }

	/** The setup and the fight; call Recalculate after editing it. */
	UBalancePreset& GetPreset() const { return *Preset; }
	void Recalculate();

	/** Damage of the fight by enemy level. */
	const TArray<FBalanceCurvePoint>& GetCurve() const { return Curve; }
	const FBalanceLimit& GetLimit() const { return Limit; }
	float GetPlayerHealth() const { return Params.PlayerHealth; }
	/** The limit in words. */
	FText GetSummary() const;

	/** The curve is new. */
	FSimpleMulticastDelegate& GetChangedDelegate() { return ChangedDelegate; }

private:
	TStrongObjectPtr<UBalancePreset> Preset;
	FBalanceEncounterParams Params;
	TArray<FBalanceCurvePoint> Curve;
	FBalanceLimit Limit;
	FSimpleMulticastDelegate ChangedDelegate;
};
