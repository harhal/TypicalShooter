#include "UI/Slate/PixelHitMarker.h"

#include "UI/Style/HudStyle.h"

const FHitMarkerLook& PixelHitMarker::For(const FHitMarker& Marker)
{
	const UCombatHudSettings& Settings = UCombatHudSettings::Get();
	return Marker.bCrit ? Settings.CritMark : Marker.bWeakSpot ? Settings.WeakSpotMark : Settings.HitMark;
}

TArray<FSlateRect> PixelHitMarker::Rects(const FHitMarker& Marker)
{
	const FHitMarkerLook& Look = For(Marker);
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
		const float Near = static_cast<float>(Look.Offset + Look.Length + UCombatHudSettings::Get().MarkTickGap);
		const float Far = Near + static_cast<float>(UCombatHudSettings::Get().MarkTickLength);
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
	const float Time = UCombatHudSettings::Get().HitMarkerTime;
	return Age < 0.f || Age >= Time ? 0.f : 1.f - Age / Time;
}
