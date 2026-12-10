#include "UI/Slate/PixelCrosshair.h"

#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "UI/Slate/PixelHitMarker.h"

int32 PixelCrosshair::Size(const FPixelCrosshairShape& Shape)
{
	return 2 * (Shape.Gap + Shape.Length) + Shape.Thickness;
}

TArray<FSlateRect> PixelCrosshair::Rects(const FPixelCrosshairShape& Shape)
{
	const float Side = static_cast<float>(Size(Shape));
	const float Arm = static_cast<float>(Shape.Length);
	const float Near = static_cast<float>(Shape.Gap + Shape.Length);  // where the centre column starts
	const float Far = Near + static_cast<float>(Shape.Thickness);    // where it ends
	TArray<FSlateRect> Result = {
		FSlateRect(0.f, Near, Arm, Far),        // left
		FSlateRect(Side - Arm, Near, Side, Far), // right
		FSlateRect(Near, 0.f, Far, Arm),         // top
		FSlateRect(Near, Side - Arm, Far, Side), // bottom
	};
	if (Shape.bCenterDot)
	{
		Result.Add(FSlateRect(Near, Near, Far, Far));
	}
	return Result;
}

void SPixelCrosshair::Construct(const FArguments& InArgs)
{
	Shape = InArgs._Shape;
	Color = InArgs._Color;
}

void SPixelCrosshair::ShowHitMarker(const FHitMarker& Marker, const double Now)
{
	HitMarker = Marker;
	HitMarkerShown = Now;
	// Repaint while it fades.
	RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateLambda([this](double, float)
	{
		Invalidate(EInvalidateWidgetReason::Paint);
		return GetActiveHitMarker(FPlatformTime::Seconds()).IsSet() ? EActiveTimerReturnType::Continue : EActiveTimerReturnType::Stop;
	}));
}

TOptional<FHitMarker> SPixelCrosshair::GetActiveHitMarker(const double Now) const
{
	return HitMarkerShown >= 0.0 && PixelHitMarker::Alpha(static_cast<float>(Now - HitMarkerShown)) > 0.f
		? TOptional<FHitMarker>(HitMarker) : TOptional<FHitMarker>();
}

FVector2D SPixelCrosshair::ComputeDesiredSize(float) const
{
	const float Side = static_cast<float>(PixelCrosshair::Size(Shape));
	return FVector2D(Side, Side);
}

int32 SPixelCrosshair::OnPaint(const FPaintArgs&, const FGeometry& AllottedGeometry, const FSlateRect&,
	FSlateWindowElementList& OutDrawElements, const int32 LayerId, const FWidgetStyle& InWidgetStyle, bool) const
{
	const FSlateBrush* Brush = FCoreStyle::Get().GetBrush("WhiteBrush");
	const FLinearColor Tint = Color.Get().GetColor(InWidgetStyle) * InWidgetStyle.GetColorAndOpacityTint();
	for (const FSlateRect& Rect : PixelCrosshair::Rects(Shape))
	{
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId,
			AllottedGeometry.ToPaintGeometry(Rect.GetSize2f(), FSlateLayoutTransform(Rect.GetTopLeft2f())),
			Brush, ESlateDrawEffect::None, Tint);
	}
	const double Now = FPlatformTime::Seconds();
	if (const TOptional<FHitMarker> Marker = GetActiveHitMarker(Now))
	{
		// Around the centre of the crosshair square, may reach past its bounds.
		const FVector2f Center = AllottedGeometry.GetLocalSize() * 0.5f;
		FLinearColor MarkerTint = PixelHitMarker::For(*Marker).Color * InWidgetStyle.GetColorAndOpacityTint();
		MarkerTint.A *= PixelHitMarker::Alpha(static_cast<float>(Now - HitMarkerShown));
		for (const FSlateRect& Rect : PixelHitMarker::Rects(*Marker))
		{
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 1,
				AllottedGeometry.ToPaintGeometry(Rect.GetSize2f(), FSlateLayoutTransform(Center + Rect.GetTopLeft2f())),
				Brush, ESlateDrawEffect::None, MarkerTint);
		}
		return LayerId + 1;
	}
	return LayerId;
}
