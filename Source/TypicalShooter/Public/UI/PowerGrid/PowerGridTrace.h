// Power grid links drawn as circuit board traces (Docs/Features/HudStyle.md R5): the stroke across the edge two
// neighbouring cells share, routed like a PCB track - a 45 degree leg, then an axis-aligned one - in whole pixels.

#pragma once

#include "CoreMinimal.h"

namespace PowerGridTrace
{
	/** Where the trace starts / ends, as a fraction of the way between the two cell centres. */
	constexpr float StartFraction = 0.3f;
	constexpr float EndFraction = 0.7f;

	/** Polyline from FromCenter's side to ToCenter's side: 2 points if axis-aligned or 45 degrees, else 3. */
	TYPICALSHOOTER_API TArray<FVector2D> Route(const FVector2D& FromCenter, const FVector2D& ToCenter);

	/** How far the drawn trace runs beside the centre line, as a fraction of the distance between the centres (U2). */
	constexpr float SideFraction = 0.2f;

	/**
	 * Route shifted to the side of the line between the centres (to the right going From -> To), so it does not cover
	 * the spokes of the shared face, which lie on that line (HudStyle U2).
	 */
	TYPICALSHOOTER_API TArray<FVector2D> RouteBeside(const FVector2D& FromCenter, const FVector2D& ToCenter);
}
