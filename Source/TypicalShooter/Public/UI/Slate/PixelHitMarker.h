// Pixel hit marker around the crosshair centre (enemy tactics R26): a diagonal X of whole pixels, small and white for a
// plain hit, big and gold for a weak spot, red with four extra ticks for a crit. Fades out over Duration.

#pragma once

#include "CoreMinimal.h"
#include "Layout/SlateRect.h"
#include "Shooting/HitMarker.h"

namespace PixelHitMarker
{
	struct FLook
	{
		int32 Offset = 0;    // first pixel of a diagonal arm from the centre
		int32 Length = 0;    // pixels per arm
		int32 Thickness = 1;
		FLinearColor Color = FLinearColor::White;
		bool bTicks = false; // crit: orthogonal ticks outside the crosshair
	};

	constexpr float Duration = 0.3f;

	TYPICALSHOOTER_API FLook For(const FHitMarker& Marker);

	/** Pixel rects relative to the crosshair centre (0, 0). */
	TYPICALSHOOTER_API TArray<FSlateRect> Rects(const FHitMarker& Marker);

	/** Opacity Age seconds after the hit: 1 at once, 0 from Duration on. */
	TYPICALSHOOTER_API float Alpha(float Age);
}
