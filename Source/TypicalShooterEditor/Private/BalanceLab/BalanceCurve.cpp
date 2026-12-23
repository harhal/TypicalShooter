#include "BalanceLab/BalanceCurve.h"

#include "Algo/Reverse.h"
#include "BalanceLab/BalanceLabSettings.h"
#include "BalanceLab/BalanceSetup.h"

namespace BalanceCurvePrivate
{
	bool IsLost(const FBalanceCurvePoint& Point, const float PlayerHealth)
	{
		return Point.Result.Damage >= PlayerHealth || Point.Result.ClearedShare < UBalanceLabSettings::Get().MinClearedShare;
	}
}

TArray<FBalanceCurvePoint> BalanceCurves::Sweep(const float From, const float To, const float Step, const TFunctionRef<FBalanceEncounterResult(float X)> Fight)
{
	TArray<FBalanceCurvePoint> Curve;
	if (Step > 0.f)
	{
		for (int32 Index = 0; From + Index * Step < To - KINDA_SMALL_NUMBER; ++Index)
		{
			const float X = From + Index * Step;
			Curve.Add({ X, Fight(X) });
		}
	}
	Curve.Add({ To, Fight(To) });
	return Curve;
}

TArray<FBalanceCurvePoint> BalanceCurves::SweepEnemyLevel(const FBalanceEncounter& Encounter, const FBalanceSetupStats& Setup,
	const FBalanceEncounterParams& Params, const int32 From, const int32 To, const int32 Step)
{
	return Sweep(From, To, Step, [&Encounter, &Setup, &Params](const float Level)
	{
		FBalanceEncounter AtLevel = Encounter;
		AtLevel.Level = FMath::RoundToInt32(Level);
		return BalanceEncounters::Run(AtLevel, Setup, Params);
	});
}

FBalanceLimit BalanceCurves::FindLimit(const TConstArrayView<FBalanceCurvePoint> Curve, const float PlayerHealth)
{
	using namespace BalanceCurvePrivate;
	FBalanceLimit Limit;
	const int32 Lost = Curve.IndexOfByPredicate([PlayerHealth](const FBalanceCurvePoint& Point) { return IsLost(Point, PlayerHealth); });
	if (Lost == INDEX_NONE)
	{
		return Limit;
	}
	if (Lost == 0)
	{
		Limit.bLosesAtStart = true;
		return Limit;
	}
	const FBalanceCurvePoint& Before = Curve[Lost - 1];
	const FBalanceCurvePoint& After = Curve[Lost];
	// A fight lost only because it is never cleared has no damage to cross at.
	const float Share = After.Result.Damage >= PlayerHealth
		? (PlayerHealth - Before.Result.Damage) / (After.Result.Damage - Before.Result.Damage) : 1.f;
	Limit.Crossing = FMath::Lerp(Before.X, After.X, Share);
	return Limit;
}

FBalanceLimit BalanceCurves::FindLimitFromEnd(const TConstArrayView<FBalanceCurvePoint> Curve, const float PlayerHealth)
{
	TArray<FBalanceCurvePoint> Reversed(Curve);
	Algo::Reverse(Reversed);
	return FindLimit(Reversed, PlayerHealth);
}
