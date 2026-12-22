// Line chart of the balance lab: damage of a fight by enemy level against the player's health (BalanceLab R0c).

#pragma once

#include "BalanceLab/BalanceCurve.h"
#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

/** From values to pixels of the plot, Y upwards. */
struct TYPICALSHOOTEREDITOR_API FBalanceChartScale
{
	/** The plot inside the widget, without the axis labels. */
	FVector2f Origin = FVector2f::ZeroVector;
	FVector2f Size = FVector2f::ZeroVector;
	float MinX = 0.f;
	float MaxX = 1.f;
	/** Y starts at 0. */
	float MaxY = 1.f;

	FVector2f ToLocal(float X, float Y) const;
	float ToX(float LocalX) const;
};

class SBalanceCurveChart : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SBalanceCurveChart) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void SetCurve(const TArray<FBalanceCurvePoint>& InCurve, const FBalanceLimit& InLimit, float InPlayerHealth);

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(480.0, 300.0); }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out,
		int32 Layer, const FWidgetStyle& Style, bool bEnabled) const override;
	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual void OnMouseLeave(const FPointerEvent& Event) override;

private:
	FBalanceChartScale MakeScale(const FVector2f& WidgetSize) const;
	FText GetHoverText() const;
	void PaintAxes(const FGeometry& Geometry, const FBalanceChartScale& Scale, FSlateWindowElementList& Out, int32 Layer) const;
	void PaintCurve(const FGeometry& Geometry, const FBalanceChartScale& Scale, FSlateWindowElementList& Out, int32 Layer) const;
	void PaintMarks(const FGeometry& Geometry, const FBalanceChartScale& Scale, FSlateWindowElementList& Out, int32 Layer) const;

	TArray<FBalanceCurvePoint> Curve;
	FBalanceLimit Limit;
	float PlayerHealth = 100.f;
	/** Point under the mouse. */
	int32 Hovered = INDEX_NONE;
};
