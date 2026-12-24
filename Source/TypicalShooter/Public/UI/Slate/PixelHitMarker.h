// Pixel hit marker around the crosshair centre (enemy tactics R26): a diagonal X of whole pixels, small and white for a
// plain hit, big and gold for a weak spot, red with four extra ticks for a crit. Fades out; looks and time: UCombatHudSettings.

#pragma once

#include "CoreMinimal.h"
#include "Layout/SlateRect.h"
#include "Shooting/HitMarker.h"
#include "UI/CombatHud/CombatHudSettings.h"

namespace PixelHitMarker
{
	/** Look of the marker: UCombatHudSettings. */
	TYPICALSHOOTER_API const FHitMarkerLook& For(const FHitMarker& Marker);

	/** Pixel rects relative to the crosshair centre (0, 0). */
	TYPICALSHOOTER_API TArray<FSlateRect> Rects(const FHitMarker& Marker);

	/** Opacity Age seconds after the hit: 1 at once, 0 from HitMarkerTime on. */
	TYPICALSHOOTER_API float Alpha(float Age);
}
