// Flat rectangles of the bars over one enemy, in whole screen pixels (push and stun R20e). Pure geometry; SEnemyBars paints them.

#pragma once

#include "CoreMinimal.h"
#include "Layout/SlateRect.h"

struct FEnemyBars;
struct FEnemyBarsLook;
struct FHudStun;

struct FHudPaintRect
{
	FSlateRect Rect;
	FLinearColor Color = FLinearColor::White;
};

namespace EnemyBarsShape
{
	/** The size of a bar seen from Distance: smaller far away, never thinner than it may be. */
	TYPICALSHOOTER_API FIntPoint GetSize(const FIntPoint& FullSize, float Distance, const FEnemyBarsLook& Look);

	/**
	 * The stun bar alone, its inside at Min: fills dimly with a notch at the last peak, bright and emptying while stunned, striped
	 * while guarded.
	 */
	TYPICALSHOOTER_API TArray<FHudPaintRect> MakeStun(const FHudStun& Stun, double Now, const FIntPoint& Min, const FIntPoint& Size, float Opacity, const FEnemyBarsLook& Look);

	/** The health and the stun under it. Nothing while they are not shown. Bottom = the middle of their lower edge, pixels; from back to front. */
	TYPICALSHOOTER_API TArray<FHudPaintRect> Make(const FEnemyBars& Bars, double Now, const FVector2D& Bottom, float Distance, const FEnemyBarsLook& Look);
}
