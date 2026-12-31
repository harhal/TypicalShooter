// The layer of the inventory grid over the items: the arrows of their ports (ItemUpgrades R38c).

#pragma once

#include "CoreMinimal.h"
#include "UI/ItemGrid/ItemPortArrows.h"
#include "Widgets/SLeafWidget.h"

class FItemCellArt;

class TYPICALSHOOTER_API SItemArrowsLayer : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SItemArrowsLayer) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetDisplay(const FItemGridDisplay& Display, float InHexSize);
	const FItemPortArrows& GetArrows() const { return Arrows; }

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	EActiveTimerReturnType Move(double CurrentTime, float DeltaTime);

	TSharedPtr<const FItemCellArt> Art;
	FItemPortArrows Arrows;
	TWeakPtr<FActiveTimerHandle> Moving;
	float HexSize = 1.f;
};
