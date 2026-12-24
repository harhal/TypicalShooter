// Pixel crosshair: four whole-pixel strokes around a gap (+ optional centre dot), drawn as flat rectangles so it stays
// crisp. PixelCrosshair::Rects is the geometry; SPixelCrosshair paints it.

#pragma once

#include "CoreMinimal.h"
#include "Layout/SlateRect.h"
#include "Shooting/HitMarker.h"
#include "Widgets/SLeafWidget.h"
#include "PixelCrosshair.generated.h"

USTRUCT(BlueprintType)
struct FPixelCrosshairShape
{
	GENERATED_BODY()

	/** Empty pixels between the centre and each stroke. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair", meta = (ClampMin = "0"))
	int32 Gap = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair", meta = (ClampMin = "1"))
	int32 Length = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair", meta = (ClampMin = "1"))
	int32 Thickness = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair")
	bool bCenterDot = true;
};

namespace PixelCrosshair
{
	/** Side of the square the crosshair occupies, pixels. */
	TYPICALSHOOTER_API int32 Size(const FPixelCrosshairShape& Shape);

	/** Left, right, top, bottom strokes (+ centre dot), in local pixels of the Size x Size square. */
	TYPICALSHOOTER_API TArray<FSlateRect> Rects(const FPixelCrosshairShape& Shape);

	/** Rect (local units) moved onto whole physical pixels at Scale, at least one pixel each way: thin strokes would
	 *  vanish in a small window (DPI scale under 0.5). */
	TYPICALSHOOTER_API FSlateRect SnapToPixels(const FSlateRect& Rect, float Scale);
}

class TYPICALSHOOTER_API SPixelCrosshair : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SPixelCrosshair) : _Color(FLinearColor::White) {}
		SLATE_ARGUMENT(FPixelCrosshairShape, Shape)
		SLATE_ATTRIBUTE(FSlateColor, Color)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Shows Marker around the centre from Now (platform seconds) for UCombatHudSettings::HitMarkerTime. */
	void ShowHitMarker(const FHitMarker& Marker, double Now);

	/** The marker shown at Now, if any. */
	TOptional<FHitMarker> GetActiveHitMarker(double Now) const;

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

protected:
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	FPixelCrosshairShape Shape;
	TAttribute<FSlateColor> Color;
	FHitMarker HitMarker;
	double HitMarkerShown = -1.0;
};
