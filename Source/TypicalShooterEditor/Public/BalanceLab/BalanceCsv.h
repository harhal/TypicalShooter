// The balance lab's curves and tables as CSV (BalanceLab R25).

#pragma once

#include "CoreMinimal.h"

class FBalanceLabModel;
struct FBalanceKillRow;

namespace BalanceCsv
{
	/** A line per point of the axis, a column per setup. */
	TYPICALSHOOTEREDITOR_API FString MakeCurves(const FBalanceLabModel& Model);
	TYPICALSHOOTEREDITOR_API FString MakeKills(TConstArrayView<FBalanceKillRow> Rows);

	/** Writes both next to each other into Saved/BalanceLab, named by the time; returns the folder, empty = failed. */
	TYPICALSHOOTEREDITOR_API FString Save(const FBalanceLabModel& Model);
}
