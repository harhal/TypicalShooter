// Damage of a fight along an axis and where it crosses the player's health (BalanceLab R0c, R0d): the setup's limit.

#pragma once

#include "BalanceLab/BalanceEncounter.h"
#include "CoreMinimal.h"

struct FBalanceCurvePoint
{
	float X = 0.f;
	FBalanceEncounterResult Result;
};

/** Where a curve crosses the player's health. */
struct FBalanceLimit
{
	/** The setup already loses at the first point. */
	bool bLosesAtStart = false;
	/** X of the crossing, between two points; unset = lost at the start or holds to the end. */
	TOptional<float> Crossing;
};

namespace BalanceCurves
{
	/** Fights at From, From + Step, ... up to To, which is always the last point. */
	TYPICALSHOOTEREDITOR_API TArray<FBalanceCurvePoint> Sweep(float From, float To, float Step, TFunctionRef<FBalanceEncounterResult(float X)> Fight);

	/** Axis = level of the enemies; the setup stays the same. */
	TYPICALSHOOTEREDITOR_API TArray<FBalanceCurvePoint> SweepEnemyLevel(const FBalanceEncounter& Encounter, const FBalanceSetupStats& Setup,
		const FBalanceEncounterParams& Params, int32 From, int32 To, int32 Step);

	/** The first crossing. A point where the average fight costs the health or most fights are never cleared is lost. */
	TYPICALSHOOTEREDITOR_API FBalanceLimit FindLimit(TConstArrayView<FBalanceCurvePoint> Curve, float PlayerHealth);

	/** The same for an axis that makes the fight easier, from its end: lost at the start = lost even at the last point. */
	TYPICALSHOOTEREDITOR_API FBalanceLimit FindLimitFromEnd(TConstArrayView<FBalanceCurvePoint> Curve, float PlayerHealth);
}
