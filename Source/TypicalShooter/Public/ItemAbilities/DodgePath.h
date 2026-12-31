// How far a dodge that goes through enemies may go so that it does not end inside one of them (ItemUpgrades R53). Distances along the
// dash, from where it starts. Pure math.

#pragma once

#include "CoreMinimal.h"

namespace DodgePath
{
	/** Where the dodging character overlaps an enemy. */
	struct FSpan
	{
		double Enter = 0.0;
		double Exit = 0.0;
	};

	/** The span of an enemy at Offset from the start of a horizontal dash; none if the dash does not touch it. Radius and HalfHeight are
	 *  the sums of those of both characters. */
	TYPICALSHOOTER_API TOptional<FSpan> FindSpan(const FVector& Offset, const FVector& Direction, double Radius, double HalfHeight);

	/** Where a dash of Wanted ends: farther, behind the enemy it would end in, or before that enemy if a wall at Room leaves no place. */
	TYPICALSHOOTER_API double FindEnd(TArray<FSpan> Spans, double Wanted, double Room);
}
