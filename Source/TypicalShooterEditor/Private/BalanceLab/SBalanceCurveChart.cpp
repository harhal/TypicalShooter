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
	const FLinearColor Spread(0.35f, 0.35f, 0.35f);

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

	/** A line with gaps where there is no value. */
	void Curve(FSlateWindowElementList& Out, const int32 Layer, const FGeometry& Geometry, const TArray<TOptional<FVector2f>>& Points,
		const FLinearColor& Color, const float Width)
	{
		TArray<FVector2f> Run;
		for (int32 Index = 0; Index <= Points.Num(); ++Index)
		{
			if (Points.IsValidIndex(Index) && Points[Index].IsSet())
			{
				Run.Add(*Points[Index]);
				continue;
			}
			if (Run.Num() > 1)
			{
				Line(Out, Layer, Geometry, Run, Color, Width);
			}
			Run.Reset();
		}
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

float FBalanceChartScale::GetGridStep(const float MaxY)
{
	const float Rough = FMath::Max(MaxY, UE_KINDA_SMALL_NUMBER) / 5.f;
	const float Power = FMath::Pow(10.f, FMath::Floor(FMath::LogX(10.f, Rough)));
	const float Share = Rough / Power;
	return Power * (Share < 1.5f ? 1.f : Share < 3.5f ? 2.f : Share < 7.5f ? 5.f : 10.f);
}

void SBalanceCurveChart::Construct(const FArguments& InArgs)
{
	SetToolTipText(TAttribute<FText>::CreateSP(this, &SBalanceCurveChart::GetHoverText));
}

const TArray<FBalanceCurvePoint>& SBalanceCurveChart::GetFirstCurve() const
{
	static const TArray<FBalanceCurvePoint> None;
	return Data.Setups.IsEmpty() ? None : Data.Setups[0].Curve;
}

void SBalanceCurveChart::SetData(FBalanceChartData InData)
{
	Data = MoveTemp(InData);
	Hovered = GetFirstCurve().IsValidIndex(Hovered) ? Hovered : INDEX_NONE;
	Invalidate(EInvalidateWidgetReason::Paint);
}

float SBalanceCurveChart::GetMaxY() const
{
	if (Data.bShowHealth)
	{
		return GetPlayerHealth() * BalanceCurveChartPrivate::HealthsShown;
	}
	float Highest = 0.f;
	for (const FBalanceLabSetup& Setup : Data.Setups)
	{
		for (const TOptional<float>& Value : Setup.Values)
		{
			Highest = FMath::Max(Highest, Value.Get(0.f));
		}
	}
	for (const FBalanceSpreadPoint& Point : Data.Spread)
	{
		Highest = FMath::Max(Highest, Point.High.Get(0.f));
	}
	return Highest > 0.f ? Highest * 1.1f : 1.f;
}

FBalanceChartScale SBalanceCurveChart::MakeScale(const FVector2f& WidgetSize) const
{
	using namespace BalanceCurveChartPrivate;
	FBalanceChartScale Scale;
	Scale.Origin = FVector2f(Labels.Left, Labels.Top);
	Scale.Size = FVector2f(FMath::Max(WidgetSize.X - Labels.Left - Labels.Right, 1.f), FMath::Max(WidgetSize.Y - Labels.Top - Labels.Bottom, 1.f));
	Scale.MinX = Data.Axis.From;
	Scale.MaxX = Data.Axis.To;
	Scale.MaxY = GetMaxY();
	return Scale;
}

int32 SBalanceCurveChart::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out,
	const int32 Layer, const FWidgetStyle& Style, const bool bEnabled) const
{
	const FBalanceChartScale Scale = MakeScale(FVector2f(Geometry.GetLocalSize()));
	PaintAxes(Geometry, Scale, Out, Layer);
	Out.PushClip(FSlateClippingZone(Geometry.MakeChild(Scale.Size, FSlateLayoutTransform(Scale.Origin))));
	PaintSpread(Geometry, Scale, Out, Layer + 1);
	PaintCurves(Geometry, Scale, Out, Layer + 1);
	Out.PopClip();
	if (Data.bShowHealth)
	{
		PaintLimits(Geometry, Scale, Out, Layer + 2);
	}
	return Layer + 3;
}

void SBalanceCurveChart::PaintAxes(const FGeometry& Geometry, const FBalanceChartScale& Scale, FSlateWindowElementList& Out, const int32 Layer) const
{
	using namespace BalanceCurveChartPrivate;
	const float StepY = Data.bShowHealth ? GetPlayerHealth() * 0.5f : FBalanceChartScale::GetGridStep(Scale.MaxY);
	for (int32 Index = 0; Index * StepY <= Scale.MaxY + UE_KINDA_SMALL_NUMBER && StepY > 0.f; ++Index)
	{
		const float Y = Index * StepY;
		Line(Out, Layer, Geometry, { Scale.ToLocal(Scale.MinX, Y), Scale.ToLocal(Scale.MaxX, Y) }, Grid, 1.f);
		Text(Out, Layer, Geometry, FVector2f(8.f, Scale.ToLocal(Scale.MinX, Y).Y - 7.f), BalanceAxes::FormatValue(Y), Ink);
	}
	const int32 FirstTick = FMath::CeilToInt32(Scale.MinX / Data.Axis.Tick - UE_KINDA_SMALL_NUMBER);
	for (int32 Tick = FirstTick; Tick * Data.Axis.Tick <= Scale.MaxX + UE_KINDA_SMALL_NUMBER; ++Tick)
	{
		const float X = Tick * Data.Axis.Tick;
		Text(Out, Layer, Geometry, Scale.ToLocal(X, 0.f) + FVector2f(-6.f, 3.f), Data.Axis.Format(X), Ink);
	}
	Text(Out, Layer, Geometry, Scale.ToLocal(Scale.MinX, 0.f) + FVector2f(0.f, 18.f), Data.Axis.Name, Ink);
}

void SBalanceCurveChart::PaintSpread(const FGeometry& Geometry, const FBalanceChartScale& Scale, FSlateWindowElementList& Out, const int32 Layer) const
{
	using namespace BalanceCurveChartPrivate;
	const TTuple<TOptional<float> FBalanceSpreadPoint::*, FText, float> Lines[] = {
		{ &FBalanceSpreadPoint::Low, LOCTEXT("SpreadLow", "10%"), 1.f },
		{ &FBalanceSpreadPoint::Median, LOCTEXT("SpreadMedian", "random setups, median"), 2.f },
		{ &FBalanceSpreadPoint::High, LOCTEXT("SpreadHigh", "90%"), 1.f } };
	for (const auto& [Member, Label, Width] : Lines)
	{
		TArray<TOptional<FVector2f>> Points;
		// The label goes to the last point inside the plot.
		TOptional<FVector2f> LabelAt;
		for (const FBalanceSpreadPoint& Point : Data.Spread)
		{
			const TOptional<float>& Value = Point.*Member;
			Points.Add(Value.IsSet() ? Scale.ToLocal(Point.X, *Value) : TOptional<FVector2f>());
			if (Value.IsSet() && *Value < Scale.MaxY)
			{
				LabelAt = Points.Last();
			}
		}
		Curve(Out, Layer, Geometry, Points, Spread, Width);
		if (LabelAt.IsSet())
		{
			// Right-aligned inside the plot.
			const float Length = Label.ToString().Len() * 6.5f;
			Text(Out, Layer, Geometry, *LabelAt + FVector2f(-Length, -16.f), Label, Ink);
		}
	}
}

void SBalanceCurveChart::PaintCurves(const FGeometry& Geometry, const FBalanceChartScale& Scale, FSlateWindowElementList& Out, const int32 Layer) const
{
	using namespace BalanceCurveChartPrivate;
	if (Data.bShowHealth)
	{
		const float Health = GetPlayerHealth();
		Line(Out, Layer, Geometry, { Scale.ToLocal(Scale.MinX, Health), Scale.ToLocal(Scale.MaxX, Health) }, Threshold, 1.f);
	}
	if (GetFirstCurve().IsValidIndex(Hovered))
	{
		const float X = GetFirstCurve()[Hovered].X;
		Line(Out, Layer, Geometry, { Scale.ToLocal(X, 0.f), Scale.ToLocal(X, Scale.MaxY) }, Ink, 1.f);
	}
	// The edited setup on top.
	for (int32 Index = Data.Setups.Num() - 1; Index >= 0; --Index)
	{
		const FBalanceLabSetup& Setup = Data.Setups[Index];
		TArray<TOptional<FVector2f>> Points;
		for (int32 Point = 0; Point < Setup.Curve.Num(); ++Point)
		{
			const TOptional<float>& Value = Setup.Values[Point];
			Points.Add(Value.IsSet() ? Scale.ToLocal(Setup.Curve[Point].X, *Value) : TOptional<FVector2f>());
		}
		const FLinearColor Color = BalanceChartColors::Get(Setup.Slot);
		Curve(Out, Layer, Geometry, Points, Color, 2.f);
		if (Points.IsValidIndex(Hovered) && Points[Hovered].IsSet())
		{
			Dot(Out, Layer, Geometry, *Points[Hovered], Color);
		}
	}
}

void SBalanceCurveChart::PaintLimits(const FGeometry& Geometry, const FBalanceChartScale& Scale, FSlateWindowElementList& Out, const int32 Layer) const
{
	using namespace BalanceCurveChartPrivate;
	const float Health = GetPlayerHealth();
	Text(Out, Layer, Geometry, Scale.ToLocal(Scale.MinX, Health) + FVector2f(6.f, -18.f),
		FText::Format(LOCTEXT("Health", "Player health {0}"), BalanceAxes::FormatValue(Health)), Threshold);
	for (int32 Index = Data.Setups.Num() - 1; Index >= 0; --Index)
	{
		const FBalanceLabSetup& Setup = Data.Setups[Index];
		if (!Setup.Limit.Crossing.IsSet())
		{
			continue;
		}
		const FVector2f At = Scale.ToLocal(*Setup.Limit.Crossing, Setup.PlayerHealth);
		Dot(Out, Layer, Geometry, At, Index == 0 ? Threshold : BalanceChartColors::Get(Setup.Slot));
		if (Index == 0)
		{
			Text(Out, Layer, Geometry, At + FVector2f(8.f, 6.f), Data.Axis.Format(Data.Axis.GetHeld(*Setup.Limit.Crossing)), Threshold);
		}
	}
}

FReply SBalanceCurveChart::OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	const float X = MakeScale(FVector2f(Geometry.GetLocalSize())).ToX(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()).X);
	const int32 Last = GetFirstCurve().Num() - 1;
	const int32 Nearest = Last < 0 ? INDEX_NONE : FMath::Clamp(FMath::RoundToInt32((X - Data.Axis.From) / Data.Axis.Step), 0, Last);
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
	using namespace BalanceCurveChartPrivate;
	if (!GetFirstCurve().IsValidIndex(Hovered))
	{
		return FText::GetEmpty();
	}
	TArray<FText> Lines = { FText::Format(LOCTEXT("HoverX", "{0} {1}"), Data.Axis.Name, Data.Axis.Format(GetFirstCurve()[Hovered].X)) };
	for (const FBalanceLabSetup& Setup : Data.Setups)
	{
		const TOptional<float>& Value = Setup.Values[Hovered];
		if (!Data.bShowHealth)
		{
			Lines.Add(FText::Format(LOCTEXT("HoverValue", "{0}: {1}"), Setup.Name, Value.IsSet() ? BalanceAxes::FormatValue(*Value) : LOCTEXT("HoverNever", "never")));
			continue;
		}
		const FBalanceEncounterResult& Result = Setup.Curve[Hovered].Result;
		Lines.Add(FText::Format(LOCTEXT("HoverSetup", "{0}: damage {1} (1 fight of 10: {2} or more), won {3}, cleared in {4} s"), Setup.Name,
			FMath::RoundToInt32(Result.Damage), FMath::RoundToInt32(Result.DamageWorst10Percent), FText::AsPercent(Result.WinShare),
			FMath::RoundToInt32(Result.ClearTime)));
	}
	return FText::Join(FText::FromString(TEXT("\n")), Lines);
}

#undef LOCTEXT_NAMESPACE
