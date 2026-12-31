// A hexagon with the item's icon in the middle and what every face takes; reports clicks on its faces or on the whole of it.

#pragma once

#include "CoreMinimal.h"
#include "Hex/HexFaces.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "Styling/SlateBrush.h"
#include "Widgets/SLeafWidget.h"

class UTexture2D;

DECLARE_DELEGATE_OneParam(FOnItemFaceClicked, EHexFace);
DECLARE_DELEGATE_OneParam(FOnItemHexClicked, FKey);

class SItemPortsHex : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SItemPortsHex) : _Strength(1.f) {}
		/** Centre to corner. */
		SLATE_ARGUMENT(float, HexSize)
		SLATE_ARGUMENT(float, IconSize)
		SLATE_ARGUMENT(FLinearColor, LineColor)
		SLATE_ATTRIBUTE(TArray<FItemPort>, Ports)
		SLATE_ATTRIBUTE(UTexture2D*, Icon)
		/** How much of its colours the hexagon shows, 0..1. */
		SLATE_ATTRIBUTE(float, Strength)
		/** Bound = a face is chosen by the click, and the names of the ports are written. */
		SLATE_EVENT(FOnItemFaceClicked, OnFaceClicked)
		/** Bound = the hexagon is clicked as a whole. */
		SLATE_EVENT(FOnItemHexClicked, OnClicked)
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
	void PaintName(const FItemPort& Port, const FVector2D& Middle, const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const;
	int32 PaintMiddle(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const;

	TAttribute<TArray<FItemPort>> Ports;
	TAttribute<UTexture2D*> Icon;
	TAttribute<float> Strength;
	FOnItemFaceClicked OnFaceClicked;
	FOnItemHexClicked OnClicked;
	float HexSize = 0.f;
	float IconSize = 0.f;
	FLinearColor LineColor = FLinearColor::White;
	TOptional<EHexFace> Hovered;
	mutable FSlateBrush IconBrush;
};
