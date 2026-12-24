// Line chart of the balance lab, a line per setup; the damage is shown against the player's health (BalanceLab R0c-R0e).

#pragma once

#include "BalanceLab/BalanceLabLookSettings.h"
#include "BalanceLab/BalanceLabModel.h"
#include "BalanceLab/BalanceLabSettings.h"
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

	/** A round distance between the grid lines up to MaxY (GridLines and GridSteps of UBalanceLabLookSettings). */
	static float GetGridStep(float MaxY);
};

namespace BalanceChartColors
{
	/** Of a setup's line, by FBalanceLabSetup::Slot. */
	FLinearColor Get(int32 Slot);
}

struct FBalanceChartData
{
	/** The first one is the edited one: its health line and its limit are labelled. */
	TArray<FBalanceLabSetup> Setups;
	FBalanceAxisInfo Axis;
	bool bShowHealth = true;
	/** Of random setups, behind the lines. */
	TArray<FBalanceSpreadPoint> Spread;
};

class SBalanceCurveChart : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SBalanceCurveChart) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void SetData(FBalanceChartData InData);

	virtual FVector2D ComputeDesiredSize(float) const override { return UBalanceLabLookSettings::Get().ChartSize; }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out,
		int32 Layer, const FWidgetStyle& Style, bool bEnabled) const override;
	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual void OnMouseLeave(const FPointerEvent& Event) override;

private:
	/** All curves have the same X. */
	const TArray<FBalanceCurvePoint>& GetFirstCurve() const;
	float GetPlayerHealth() const { return Data.Setups.IsEmpty() ? UBalanceLabSettings::Get().PlayerHealth : Data.Setups[0].PlayerHealth; }
	float GetMaxY() const;
	FBalanceChartScale MakeScale(const FVector2f& WidgetSize) const;
	FText GetHoverText() const;
	void PaintAxes(const FGeometry& Geometry, const FBalanceChartScale& Scale, FSlateWindowElementList& Out, int32 Layer) const;
	void PaintSpread(const FGeometry& Geometry, const FBalanceChartScale& Scale, FSlateWindowElementList& Out, int32 Layer) const;
	void PaintCurves(const FGeometry& Geometry, const FBalanceChartScale& Scale, FSlateWindowElementList& Out, int32 Layer) const;
	void PaintLimits(const FGeometry& Geometry, const FBalanceChartScale& Scale, FSlateWindowElementList& Out, int32 Layer) const;

	FBalanceChartData Data;
	/** Point under the mouse. */
	int32 Hovered = INDEX_NONE;
};
