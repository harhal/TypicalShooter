#include "UI/Slate/EnemyBarsShape.h"

#include "UI/CombatHud/EnemyBars.h"
#include "UI/CombatHud/EnemyBarsLook.h"
#include "UI/Style/HudStyle.h"

namespace EnemyBarsShapePrivate
{
	/** Whole pixels: how much of Width a share takes; something is never nothing. */
	int32 ToPixels(const float Share, const int32 Width)
	{
		return Share > 0.f ? FMath::Clamp(FMath::RoundToInt32(Share * Width), 1, Width) : 0;
	}

	struct FPainter
	{
		TArray<FHudPaintRect>& Rects;
		float Opacity = 1.f;

		void Add(const FIntPoint& Min, const FIntPoint& Size, const EHudColor Color) const
		{
			if (Size.X > 0 && Size.Y > 0)
			{
				FLinearColor Tint = HudStyle::Color(Color);
				Tint.A *= Opacity;
				Rects.Add({ FSlateRect(Min.X, Min.Y, Min.X + Size.X, Min.Y + Size.Y), Tint });
			}
		}

		/** The frame and the back of a bar whose inside is at Min. */
		void AddBack(const FIntPoint& Min, const FIntPoint& Size, const FEnemyBarsLook& Look) const
		{
			const FIntPoint Frame(Look.Frame, Look.Frame);
			Add(Min - Frame, Size + Frame * 2, Look.FrameColor);
			Add(Min, Size, Look.BackColor);
		}
	};
}

FIntPoint EnemyBarsShape::GetSize(const FIntPoint& FullSize, const float Distance, const FEnemyBarsLook& Look)
{
	const float Scale = Distance > Look.FullSizeDistance ? FMath::Max(Look.MinScale, Look.FullSizeDistance / Distance) : 1.f;
	return FIntPoint(FMath::RoundToInt32(FullSize.X * Scale), FMath::Max(Look.MinThickness, FMath::RoundToInt32(FullSize.Y * Scale)));
}

TArray<FHudPaintRect> EnemyBarsShape::Make(const FEnemyBars& Bars, const double Now, const FVector2D& Bottom, const float Distance, const FEnemyBarsLook& Look)
{
	using namespace EnemyBarsShapePrivate;
	TArray<FHudPaintRect> Rects;
	const FPainter Painter{ Rects, Bars.GetOpacity(Now, Look) };
	if (Painter.Opacity <= 0.f)
	{
		return Rects;
	}
	const FIntPoint Size = GetSize(Look.HealthSize, Distance, Look);
	const FIntPoint Min(FMath::RoundToInt32(Bottom.X) - Size.X / 2, FMath::RoundToInt32(Bottom.Y) - Look.Frame - Size.Y);
	const int32 Filled = ToPixels(Bars.GetHealth(), Size.X);
	Painter.AddBack(Min, Size, Look);
	Painter.Add(Min + FIntPoint(Filled, 0), FIntPoint(ToPixels(Bars.GetTrail(Now, Look), Size.X) - Filled, Size.Y), Look.TrailColor);
	Painter.Add(Min, FIntPoint(Filled, Size.Y), Look.HealthColor);
	return Rects;
}
