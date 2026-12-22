// Line chart of the balance lab: damage of a fight by enemy level against the player's health, a line per setup
// (BalanceLab R0c, R0e).

#pragma once

#include "BalanceLab/BalanceLabModel.h"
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

namespace BalanceChartColors
{
	/** Of a setup's line, by FBalanceLabSetup::Slot. */
	FLinearColor Get(int32 Slot);
}

class SBalanceCurveChart : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SBalanceCurveChart) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	/** The first one is the edited one: its health line and its limit are labelled. */
	void SetSetups(TArray<FBalanceLabSetup> InSetups);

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

	/** All curves have the same X. */
	const TArray<FBalanceCurvePoint>& GetFirstCurve() const;
	float GetPlayerHealth() const { return Setups.IsEmpty() ? 100.f : Setups[0].PlayerHealth; }

	TArray<FBalanceLabSetup> Setups;
	/** Point under the mouse. */
	int32 Hovered = INDEX_NONE;
};
