#include "UI/Slate/HudPaint.h"

#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"
#include "Styling/WidgetStyle.h"
#include "UI/Style/HudStyle.h"

void HudPaint::AddRects(const TArray<FHudPaintRect>& Rects, const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, const int32 LayerId, const FWidgetStyle& Style)
{
	const float Scale = Geometry.Scale;
	for (const FHudPaintRect& Each : Rects)
	{
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId,
			Geometry.ToPaintGeometry(Each.Rect.GetSize2f() / Scale, FSlateLayoutTransform(Each.Rect.GetTopLeft2f() / Scale)),
			HudStyle::WhiteBrush(), ESlateDrawEffect::None, Each.Color * Style.GetColorAndOpacityTint());
	}
}
