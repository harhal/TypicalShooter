#include "BalanceLab/SBalanceCurveChart.h"

#include "BalanceLab/BalanceLabLookSettings.h"
#include "Rendering/DrawElements.h"
#include "Styling/AppStyle.h"
#include "Styling/CoreStyle.h"

namespace BalanceCurveChartPrivate
{
	const UBalanceLabLookSettings& Look() { return UBalanceLabLookSettings::Get(); }

	void Line(FSlateWindowElementList& Out, const int32 Layer, const FGeometry& Geometry, const TArray<FVector2f>& Points, const FLinearColor& Color,
		const float Width)
	{
		FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, Color, true, Width);
	}

	void Text(FSlateWindowElementList& Out, const int32 Layer, const FGeometry& Geometry, const FVector2f& At, const FText& Label, const FLinearColor& Color)
	{
		FSlateDrawElement::MakeText(Out, Layer, Geometry.ToPaintGeometry(Geometry.GetLocalSize(), FSlateLayoutTransform(At)), Label,
			Look().ChartFont.Get(), ESlateDrawEffect::None, Color);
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
		static const FSlateRoundedBoxBrush Brush(FLinearColor::White, Look().DotSize * 0.5f);
		const float Diameter = Look().DotSize;
		FSlateDrawElement::MakeBox(Out, Layer, Geometry.ToPaintGeometry(FVector2f(Diameter), FSlateLayoutTransform(At - FVector2f(Diameter * 0.5f))),
			&Brush, ESlateDrawEffect::None, Color);
	}
}

FLinearColor BalanceChartColors::Get(const int32 Slot)
{
	const TArray<FColor>& Colors = UBalanceLabLookSettings::Get().SetupColors;
	return Colors.IsEmpty() ? FLinearColor::White : FLinearColor(Colors[FMath::Clamp(Slot, 0, Colors.Num() - 1)]);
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
	const UBalanceLabLookSettings& Look = UBalanceLabLookSettings::Get();
	const float Rough = FMath::Max(MaxY, UE_KINDA_SMALL_NUMBER) / Look.GridLines;
	if (Look.GridSteps.IsEmpty() || Look.GridSteps.Last() <= 1.f)
	{
		return Rough;
	}
	const float Base = Look.GridSteps.Last();
	const float Power = FMath::Pow(Base, FMath::Floor(FMath::LogX(Base, Rough)));
	float Nearest = Look.GridSteps[0];
	for (const float Step : Look.GridSteps)
	{
		Nearest = FMath::Abs(Rough / Power - Step) <= FMath::Abs(Rough / Power - Nearest) ? Step : Nearest;
	}
	return Power * Nearest;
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
		return GetPlayerHealth() * UBalanceLabLookSettings::Get().HealthsShown;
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
	return Highest > 0.f ? Highest * UBalanceLabLookSettings::Get().Headroom : 1.f;
}

FBalanceChartScale SBalanceCurveChart::MakeScale(const FVector2f& WidgetSize) const
{
	using namespace BalanceCurveChartPrivate;
	const FMargin& Labels = Look().ChartLabels;
	FBalanceChartScale Scale;
	Scale.Origin = FVector2f(Labels.Left, Labels.Top);
	Scale.Size = FVector2f(FMath::Max(WidgetSize.X - Labels.Left - Labels.Right, 1.f), FMath::Max(WidgetSize.Y - Labels.Top - Labels.Bottom, 1.f));
	Scale.MinX = Data.Axis.From;
	Scale.MaxX = Data.Axis.To;
	Scale.MaxY = GetMaxY();
	return Scale;
}

int32 SBalanceCurveChart::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out,
	int32 Layer, const FWidgetStyle& Style, const bool bEnabled) const
{
	const FBalanceChartScale Scale = MakeScale(FVector2f(Geometry.GetLocalSize()));
	PaintAxes(Geometry, Scale, Out, Layer);
	Out.PushClip(FSlateClippingZone(Geometry.MakeChild(Scale.Size, FSlateLayoutTransform(Scale.Origin))));
	PaintSpread(Geometry, Scale, Out, ++Layer);
	PaintCurves(Geometry, Scale, Out, Layer);
	Out.PopClip();
	if (Data.bShowHealth)
	{
		PaintLimits(Geometry, Scale, Out, ++Layer);
	}
	return Layer + 1;
}

void SBalanceCurveChart::PaintAxes(const FGeometry& Geometry, const FBalanceChartScale& Scale, FSlateWindowElementList& Out, const int32 Layer) const
{
	using namespace BalanceCurveChartPrivate;
	const float StepY = Data.bShowHealth ? GetPlayerHealth() * 0.5f : FBalanceChartScale::GetGridStep(Scale.MaxY);
	for (int32 Index = 0; Index * StepY <= Scale.MaxY + UE_KINDA_SMALL_NUMBER && StepY > 0.f; ++Index)
	{
		const float Y = Index * StepY;
		Line(Out, Layer, Geometry, { Scale.ToLocal(Scale.MinX, Y), Scale.ToLocal(Scale.MaxX, Y) }, Look().GridColor, 1.f);
		Text(Out, Layer, Geometry, FVector2f(0.f, Scale.ToLocal(Scale.MinX, Y).Y) + Look().ValueLabelOffset, BalanceAxes::FormatValue(Y), Look().InkColor);
	}
	const int32 FirstTick = FMath::CeilToInt32(Scale.MinX / Data.Axis.Tick - UE_KINDA_SMALL_NUMBER);
	for (int32 Tick = FirstTick; Tick * Data.Axis.Tick <= Scale.MaxX + UE_KINDA_SMALL_NUMBER; ++Tick)
	{
		const float X = Tick * Data.Axis.Tick;
		Text(Out, Layer, Geometry, Scale.ToLocal(X, 0.f) + Look().TickLabelOffset, Data.Axis.Format(X), Look().InkColor);
	}
	Text(Out, Layer, Geometry, Scale.ToLocal(Scale.MinX, 0.f) + Look().AxisNameOffset, Data.Axis.Name, Look().InkColor);
}

void SBalanceCurveChart::PaintSpread(const FGeometry& Geometry, const FBalanceChartScale& Scale, FSlateWindowElementList& Out, const int32 Layer) const
{
	using namespace BalanceCurveChartPrivate;
	const TTuple<TOptional<float> FBalanceSpreadPoint::*, FText, float> Lines[] = {
		{ &FBalanceSpreadPoint::Low, BalanceText::Get(EBalanceText::SpreadLow), 1.f },
		{ &FBalanceSpreadPoint::Median, BalanceText::Get(EBalanceText::SpreadMedian), Look().MedianWidth },
		{ &FBalanceSpreadPoint::High, BalanceText::Get(EBalanceText::SpreadHigh), 1.f } };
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
		Curve(Out, Layer, Geometry, Points, Look().SpreadColor, Width);
		if (LabelAt.IsSet())
		{
			// Right-aligned inside the plot.
			const float Length = Label.ToString().Len() * Look().SpreadLetterWidth;
			Text(Out, Layer, Geometry, *LabelAt + FVector2f(-Length, -Look().SpreadLabelRise), Label, Look().InkColor);
		}
	}
}

void SBalanceCurveChart::PaintCurves(const FGeometry& Geometry, const FBalanceChartScale& Scale, FSlateWindowElementList& Out, const int32 Layer) const
{
	using namespace BalanceCurveChartPrivate;
	if (Data.bShowHealth)
	{
		const float Health = GetPlayerHealth();
		Line(Out, Layer, Geometry, { Scale.ToLocal(Scale.MinX, Health), Scale.ToLocal(Scale.MaxX, Health) }, Look().ThresholdColor, 1.f);
	}
	if (GetFirstCurve().IsValidIndex(Hovered))
	{
		const float X = GetFirstCurve()[Hovered].X;
		Line(Out, Layer, Geometry, { Scale.ToLocal(X, 0.f), Scale.ToLocal(X, Scale.MaxY) }, Look().InkColor, 1.f);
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
		Curve(Out, Layer, Geometry, Points, Color, Look().CurveWidth);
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
	Text(Out, Layer, Geometry, Scale.ToLocal(Scale.MinX, Health) + Look().HealthLabelOffset,
		FText::Format(BalanceText::Get(EBalanceText::HealthLine), BalanceAxes::FormatValue(Health)), Look().ThresholdColor);
	for (int32 Index = Data.Setups.Num() - 1; Index >= 0; --Index)
	{
		const FBalanceLabSetup& Setup = Data.Setups[Index];
		if (!Setup.Limit.Crossing.IsSet())
		{
			continue;
		}
		const FVector2f At = Scale.ToLocal(*Setup.Limit.Crossing, Setup.PlayerHealth);
		Dot(Out, Layer, Geometry, At, Index == 0 ? Look().ThresholdColor : BalanceChartColors::Get(Setup.Slot));
		if (Index == 0)
		{
			Text(Out, Layer, Geometry, At + Look().LimitLabelOffset, Data.Axis.Format(Data.Axis.GetHeld(*Setup.Limit.Crossing)), Look().ThresholdColor);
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
	FTextBuilder Lines;
	Lines.AppendLine(FText::Format(BalanceText::Get(EBalanceText::HoverX), Data.Axis.Name, Data.Axis.Format(GetFirstCurve()[Hovered].X)));
	for (const FBalanceLabSetup& Setup : Data.Setups)
	{
		const TOptional<float>& Value = Setup.Values[Hovered];
		if (!Data.bShowHealth)
		{
			Lines.AppendLine(FText::Format(BalanceText::Get(EBalanceText::HoverValue), Setup.Name, Value.IsSet() ? BalanceAxes::FormatValue(*Value) : BalanceText::Get(EBalanceText::Never)));
			continue;
		}
		const FBalanceEncounterResult& Result = Setup.Curve[Hovered].Result;
		Lines.AppendLine(FText::Format(BalanceText::Get(EBalanceText::HoverSetup), Setup.Name,
			FMath::RoundToInt32(Result.Damage), FMath::RoundToInt32(Result.DamageWorstTail), FText::AsPercent(Result.WinShare),
			FMath::RoundToInt32(Result.ClearTime)));
	}
	return Lines.ToText();
}
