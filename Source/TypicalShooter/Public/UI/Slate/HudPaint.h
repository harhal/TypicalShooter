// Paints flat rectangles given in whole screen pixels.

#pragma once

#include "CoreMinimal.h"
#include "UI/Slate/EnemyBarsShape.h"

class FSlateWindowElementList;
class FWidgetStyle;
struct FGeometry;

namespace HudPaint
{
	/** Rects are from the top left corner of Geometry. */
	void AddRects(const TArray<FHudPaintRect>& Rects, const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& Style);
}
