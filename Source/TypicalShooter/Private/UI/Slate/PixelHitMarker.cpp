#include "UI/Slate/PixelHitMarker.h"

#include "UI/Style/HudStyle.h"

PixelHitMarker::FLook PixelHitMarker::For(const FHitMarker& Marker)
{
	FLook Look;
	if (Marker.bCrit)
	{
		Look = { 5, 5, 2, HudStyle::Color(EHudColor::Danger), true };
	}
	else if (Marker.bWeakSpot)
	{
		Look = { 5, 5, 2, HudStyle::Color(EHudColor::Interactive), false };
	}
	else
	{
		Look = { 4, 3, 2, HudStyle::Color(EHudColor::Text), false };
	}
	return Look;
}

TArray<FSlateRect> PixelHitMarker::Rects(const FHitMarker& Marker)
{
	const FLook Look = For(Marker);
	const float T = static_cast<float>(Look.Thickness);
	TArray<FSlateRect> Result;
	// Diagonal arms: one T x T pixel per step, centred on the diagonal.
	for (int32 Step = 0; Step < Look.Length; ++Step)
	{
		const float D = static_cast<float>(Look.Offset + Step);
		for (const FVector2f Sign : { FVector2f(1.f, 1.f), FVector2f(-1.f, 1.f), FVector2f(1.f, -1.f), FVector2f(-1.f, -1.f) })
		{
			const FVector2f Center(Sign.X * D, Sign.Y * D);
			Result.Add(FSlateRect(Center.X - T * 0.5f, Center.Y - T * 0.5f, Center.X + T * 0.5f, Center.Y + T * 0.5f));
		}
	}
	if (Look.bTicks)
	{
		// Orthogonal ticks past the end of the arms.
		const float Near = static_cast<float>(Look.Offset + Look.Length + 3);
		const float Far = Near + 4.f;
		const float H = T * 0.5f;
		Result.Add(FSlateRect(-Far, -H, -Near, H));
		Result.Add(FSlateRect(Near, -H, Far, H));
		Result.Add(FSlateRect(-H, -Far, H, -Near));
		Result.Add(FSlateRect(-H, Near, H, Far));
	}
	return Result;
}

float PixelHitMarker::Alpha(const float Age)
{
	return Age < 0.f || Age >= Duration ? 0.f : 1.f - Age / Duration;
}
