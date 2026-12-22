#include "BalanceLab/SBalanceCurveChart.h"

#include "Rendering/DrawElements.h"
#include "Styling/AppStyle.h"
#include "Styling/CoreStyle.h"

#define LOCTEXT_NAMESPACE "BalanceLab"

namespace BalanceCurveChartPrivate
{
	const FMargin Labels(44.f, 12.f, 16.f, 36.f);
	/** Higher damage leaves the plot: how far past death does not matter. */
	constexpr float HealthsShown = 2.5f;
	const FLinearColor Threshold(0.85f, 0.85f, 0.85f);
	const FLinearColor Grid(1.f, 1.f, 1.f, 0.08f);
	const FLinearColor Ink(0.6f, 0.6f, 0.6f);

	void Line(FSlateWindowElementList& Out, const int32 Layer, const FGeometry& Geometry, const TArray<FVector2f>& Points, const FLinearColor& Color,
		const float Width)
	{
		FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, Color, true, Width);
	}

	void Text(FSlateWindowElementList& Out, const int32 Layer, const FGeometry& Geometry, const FVector2f& At, const FText& Label, const FLinearColor& Color)
	{
		FSlateDrawElement::MakeText(Out, Layer, Geometry.ToPaintGeometry(Geometry.GetLocalSize(), FSlateLayoutTransform(At)), Label,
			FCoreStyle::GetDefaultFontStyle("Regular", 9), ESlateDrawEffect::None, Color);
	}

	void Dot(FSlateWindowElementList& Out, const int32 Layer, const FGeometry& Geometry, const FVector2f& At, const FLinearColor& Color)
	{
		constexpr float Diameter = 9.f;
		static const FSlateRoundedBoxBrush Brush(FLinearColor::White, Diameter * 0.5f);
		FSlateDrawElement::MakeBox(Out, Layer, Geometry.ToPaintGeometry(FVector2f(Diameter), FSlateLayoutTransform(At - FVector2f(Diameter * 0.5f))),
			&Brush, ESlateDrawEffect::None, Color);
	}
}

FLinearColor BalanceChartColors::Get(const int32 Slot)
{
	// Told apart in every pair, also by the colour blind; a fourth one would not be (FBalanceLabModel::MaxSetups).
	static const FLinearColor Colors[FBalanceLabModel::MaxSetups] = { FLinearColor(FColor(0x33, 0x8C, 0xED)),
		FLinearColor(FColor(0xE7, 0x66, 0x24)), FLinearColor(FColor(0x00, 0xA8, 0x88)) };
	return Colors[FMath::Clamp(Slot, 0, FBalanceLabModel::MaxSetups - 1)];
}

FVector2f FBalanceChartScale::ToLocal(const float X, const float Y) const
{
	const float ShareX = (X - MinX) / FMath::Max(MaxX - MinX, UE_KINDA_SMALL_NUMBER);
	const float ShareY = Y / FMath::Max(MaxY, UE_KINDA_SMALL_NUMBER);
	return Origin + FVector2f(ShareX * Size.X, (1.f - ShareY) * Size.Y);
}

float FBalanceChartScale::ToX(const float LocalX) const
{
	return FMath::Lerp(MinX, MaxX, (LocalX - Origin.X) / FMath::Max(Size.X, 1.f));
}

void SBalanceCurveChart::Construct(const FArguments& InArgs)
{
	SetToolTipText(TAttribute<FText>::CreateSP(this, &SBalanceCurveChart::GetHoverText));
}

const TArray<FBalanceCurvePoint>& SBalanceCurveChart::GetFirstCurve() const
{
	static const TArray<FBalanceCurvePoint> None;
	return Setups.IsEmpty() ? None : Setups[0].Curve;
}

void SBalanceCurveChart::SetSetups(TArray<FBalanceLabSetup> InSetups)
{
	Setups = MoveTemp(InSetups);
	Hovered = GetFirstCurve().IsValidIndex(Hovered) ? Hovered : INDEX_NONE;
	Invalidate(EInvalidateWidgetReason::Paint);
}

FBalanceChartScale SBalanceCurveChart::MakeScale(const FVector2f& WidgetSize) const
{
	using namespace BalanceCurveChartPrivate;
	const TArray<FBalanceCurvePoint>& Curve = GetFirstCurve();
	FBalanceChartScale Scale;
	Scale.Origin = FVector2f(Labels.Left, Labels.Top);
	Scale.Size = FVector2f(FMath::Max(WidgetSize.X - Labels.Left - Labels.Right, 1.f), FMath::Max(WidgetSize.Y - Labels.Top - Labels.Bottom, 1.f));
	Scale.MinX = Curve.IsEmpty() ? 0.f : Curve[0].X;
	Scale.MaxX = Curve.IsEmpty() ? 1.f : Curve.Last().X;
	Scale.MaxY = GetPlayerHealth() * HealthsShown;
	return Scale;
}

int32 SBalanceCurveChart::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out,
	const int32 Layer, const FWidgetStyle& Style, const bool bEnabled) const
{
	const FBalanceChartScale Scale = MakeScale(FVector2f(Geometry.GetLocalSize()));
	PaintAxes(Geometry, Scale, Out, Layer);
	Out.PushClip(FSlateClippingZone(Geometry.MakeChild(Scale.Size, FSlateLayoutTransform(Scale.Origin))));
	PaintCurve(Geometry, Scale, Out, Layer + 1);
	Out.PopClip();
	PaintMarks(Geometry, Scale, Out, Layer + 2);
	return Layer + 3;
}

void SBalanceCurveChart::PaintAxes(const FGeometry& Geometry, const FBalanceChartScale& Scale, FSlateWindowElementList& Out, const int32 Layer) const
{
	using namespace BalanceCurveChartPrivate;
	const float StepY = GetPlayerHealth() * 0.5f;
	for (int32 Index = 0; Index * StepY <= Scale.MaxY + UE_KINDA_SMALL_NUMBER && StepY > 0.f; ++Index)
	{
		const float Y = Index * StepY;
		Line(Out, Layer, Geometry, { Scale.ToLocal(Scale.MinX, Y), Scale.ToLocal(Scale.MaxX, Y) }, Grid, 1.f);
		Text(Out, Layer, Geometry, FVector2f(8.f, Scale.ToLocal(Scale.MinX, Y).Y - 7.f), FText::AsNumber(FMath::RoundToInt32(Y)), Ink);
	}
	for (int32 Level = FMath::DivideAndRoundUp(FMath::RoundToInt32(Scale.MinX), 10) * 10; Level <= Scale.MaxX; Level += 10)
	{
		Text(Out, Layer, Geometry, Scale.ToLocal(Level, 0.f) + FVector2f(-6.f, 3.f), FText::AsNumber(Level), Ink);
	}
	Text(Out, Layer, Geometry, Scale.ToLocal(Scale.MinX, 0.f) + FVector2f(0.f, 18.f), LOCTEXT("AxisX", "Enemy level"), Ink);
}

void SBalanceCurveChart::PaintCurve(const FGeometry& Geometry, const FBalanceChartScale& Scale, FSlateWindowElementList& Out, const int32 Layer) const
{
	using namespace BalanceCurveChartPrivate;
	const float Health = GetPlayerHealth();
	Line(Out, Layer, Geometry, { Scale.ToLocal(Scale.MinX, Health), Scale.ToLocal(Scale.MaxX, Health) }, Threshold, 1.f);
	if (GetFirstCurve().IsValidIndex(Hovered))
	{
		const float X = GetFirstCurve()[Hovered].X;
		Line(Out, Layer, Geometry, { Scale.ToLocal(X, 0.f), Scale.ToLocal(X, Scale.MaxY) }, Ink, 1.f);
	}
	// The edited setup on top.
	for (int32 Index = Setups.Num() - 1; Index >= 0; --Index)
	{
		const FLinearColor Color = BalanceChartColors::Get(Setups[Index].Slot);
		TArray<FVector2f> Points;
		for (const FBalanceCurvePoint& Point : Setups[Index].Curve)
		{
			Points.Add(Scale.ToLocal(Point.X, Point.Result.Damage));
		}
		if (Points.Num() > 1)
		{
			Line(Out, Layer, Geometry, Points, Color, 2.f);
		}
		if (Points.IsValidIndex(Hovered))
		{
			Dot(Out, Layer, Geometry, Points[Hovered], Color);
		}
	}
}

void SBalanceCurveChart::PaintMarks(const FGeometry& Geometry, const FBalanceChartScale& Scale, FSlateWindowElementList& Out, const int32 Layer) const
{
	using namespace BalanceCurveChartPrivate;
	const float Health = GetPlayerHealth();
	Text(Out, Layer, Geometry, Scale.ToLocal(Scale.MinX, Health) + FVector2f(6.f, -18.f),
		FText::Format(LOCTEXT("Health", "Player health {0}"), FText::AsNumber(FMath::RoundToInt32(Health))), Threshold);
	for (int32 Index = Setups.Num() - 1; Index >= 0; --Index)
	{
		const FBalanceLabSetup& Setup = Setups[Index];
		if (!Setup.Limit.Crossing.IsSet())
		{
			continue;
		}
		const FVector2f At = Scale.ToLocal(*Setup.Limit.Crossing, Setup.PlayerHealth);
		Dot(Out, Layer, Geometry, At, Index == 0 ? Threshold : BalanceChartColors::Get(Setup.Slot));
		if (Index == 0)
		{
			Text(Out, Layer, Geometry, At + FVector2f(8.f, 6.f),
				FText::Format(LOCTEXT("Crossing", "Level {0}"), FMath::FloorToInt32(*Setup.Limit.Crossing)), Threshold);
		}
	}
}

FReply SBalanceCurveChart::OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	const float X = MakeScale(FVector2f(Geometry.GetLocalSize())).ToX(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()).X);
	const TArray<FBalanceCurvePoint>& Curve = GetFirstCurve();
	int32 Nearest = INDEX_NONE;
	for (int32 Index = 0; Index < Curve.Num(); ++Index)
	{
		if (Nearest == INDEX_NONE || FMath::Abs(Curve[Index].X - X) < FMath::Abs(Curve[Nearest].X - X))
		{
			Nearest = Index;
		}
	}
	if (Nearest != Hovered)
	{
		Hovered = Nearest;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
	return FReply::Unhandled();
}

void SBalanceCurveChart::OnMouseLeave(const FPointerEvent& Event)
{
	SLeafWidget::OnMouseLeave(Event);
	Hovered = INDEX_NONE;
	Invalidate(EInvalidateWidgetReason::Paint);
}

FText SBalanceCurveChart::GetHoverText() const
{
	if (!GetFirstCurve().IsValidIndex(Hovered))
	{
		return FText::GetEmpty();
	}
	TArray<FText> Lines = { FText::Format(LOCTEXT("HoverLevel", "Enemy level {0}"), FMath::RoundToInt32(GetFirstCurve()[Hovered].X)) };
	for (const FBalanceLabSetup& Setup : Setups)
	{
		const FBalanceEncounterResult& Result = Setup.Curve[Hovered].Result;
		Lines.Add(FText::Format(LOCTEXT("HoverSetup", "{0}: damage {1} (1 fight of 10: {2} or more), won {3}, cleared in {4} s"), Setup.Name,
			FMath::RoundToInt32(Result.Damage), FMath::RoundToInt32(Result.DamageWorst10Percent), FText::AsPercent(Result.WinShare),
			FMath::RoundToInt32(Result.ClearTime)));
	}
	return FText::Join(FText::FromString(TEXT("\n")), Lines);
}

#undef LOCTEXT_NAMESPACE
