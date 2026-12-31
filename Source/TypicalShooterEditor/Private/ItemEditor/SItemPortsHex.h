// A big hexagon with the item's icon in the middle and what every face takes; a click on a face is reported.

#pragma once

#include "CoreMinimal.h"
#include "Hex/HexFaces.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "Styling/SlateBrush.h"
#include "Widgets/SLeafWidget.h"

class UTexture2D;

DECLARE_DELEGATE_OneParam(FOnItemFaceClicked, EHexFace);

class SItemPortsHex : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SItemPortsHex) {}
		SLATE_ATTRIBUTE(TArray<FItemPort>, Ports)
		SLATE_ATTRIBUTE(UTexture2D*, Icon)
		SLATE_EVENT(FOnItemFaceClicked, OnFaceClicked)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual FVector2D ComputeDesiredSize(float) const override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& WidgetStyle, bool bParentEnabled) const override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual void OnMouseLeave(const FPointerEvent& Event) override;

private:
	/** Both return the highest layer they used. */
	int32 PaintFace(EHexFace Face, const FItemPort* Port, const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const;
	int32 PaintMiddle(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const;

	TAttribute<TArray<FItemPort>> Ports;
	TAttribute<UTexture2D*> Icon;
	FOnItemFaceClicked OnFaceClicked;
	TOptional<EHexFace> Hovered;
	mutable FSlateBrush IconBrush;
};
