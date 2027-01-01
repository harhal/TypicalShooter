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
		void AddBack(const FIntPoint& Min, const FIntPoint& Size, const FEnemyBarsLook& Look, const EHudColor FrameColor) const
		{
			const FIntPoint Frame(Look.Frame, Look.Frame);
			Add(Min - Frame, Size + Frame * 2, FrameColor);
			Add(Min, Size, Look.BackColor);
		}

		void AddStripes(const FIntPoint& Min, const FIntPoint& Size, const int32 Step, const EHudColor Color) const
		{
			for (int32 X = 0; Step > 0 && X < Size.X; X += 2 * Step)
			{
				Add(Min + FIntPoint(X, 0), FIntPoint(FMath::Min(Step, Size.X - X), Size.Y), Color);
			}
		}
	};
}

FIntPoint EnemyBarsShape::GetSize(const FIntPoint& FullSize, const float Distance, const FEnemyBarsLook& Look)
{
	const float Scale = Distance > Look.FullSizeDistance ? FMath::Max(Look.MinScale, Look.FullSizeDistance / Distance) : 1.f;
	return FIntPoint(FMath::RoundToInt32(FullSize.X * Scale), FMath::Max(Look.MinThickness, FMath::RoundToInt32(FullSize.Y * Scale)));
}

TArray<FHudPaintRect> EnemyBarsShape::MakeStun(const FHudStun& Stun, const double Now, const FIntPoint& Min, const FIntPoint& Size, const float Opacity,
	const FEnemyBarsLook& Look)
{
	using namespace EnemyBarsShapePrivate;
	TArray<FHudPaintRect> Rects;
	const FPainter Painter{ Rects, Opacity };
	Painter.AddBack(Min, Size, Look, Stun.IsGlinting(Now, Look) ? Look.GlintColor : Look.FrameColor);
	if (Stun.IsStunned(Now))
	{
		if (Stun.IsLit(Now, Look))
		{
			Painter.Add(Min, FIntPoint(ToPixels(Stun.GetStunLeft(Now), Size.X), Size.Y), Look.StunnedColor);
		}
		return Rects;
	}
	if (Stun.IsGuarded(Now))
	{
		Painter.AddStripes(Min, Size, Look.HatchStep, Look.BuildupColor);
		return Rects;
	}
	if (const float Buildup = Stun.GetBuildup(Now); Buildup > 0.f)
	{
		Painter.Add(Min, FIntPoint(ToPixels(Buildup, Size.X), Size.Y), Look.BuildupColor);
		const int32 Notch = FMath::Max(0, ToPixels(Stun.Peak, Size.X) - Look.PeakWidth);
		Painter.Add(Min + FIntPoint(Notch, 0), FIntPoint(Look.PeakWidth, Size.Y), Look.BuildupColor);
	}
	return Rects;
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
	const FIntPoint StunSize(Size.X, GetSize(FIntPoint(Size.X, Look.StunThickness), Distance, Look).Y);
	const FIntPoint StunMin(FMath::RoundToInt32(Bottom.X) - Size.X / 2, FMath::RoundToInt32(Bottom.Y) - Look.Frame - StunSize.Y);
	// One line of the frame between them.
	const FIntPoint Min = StunMin - FIntPoint(0, Look.Frame + Size.Y);
	const int32 Filled = ToPixels(Bars.GetHealth(), Size.X);
	Rects = MakeStun(Bars.GetStun(), Now, StunMin, StunSize, Painter.Opacity, Look);
	Painter.AddBack(Min, Size, Look, Look.FrameColor);
	Painter.Add(Min + FIntPoint(Filled, 0), FIntPoint(ToPixels(Bars.GetTrail(Now, Look), Size.X) - Filled, Size.Y), Look.TrailColor);
	Painter.Add(Min, FIntPoint(Filled, Size.Y), Look.HealthColor);
	return Rects;
}
