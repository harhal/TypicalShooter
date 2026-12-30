// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Slate/InventoryGridItem.h"

#include "UI/InventoryCellMetrics.h"

#include "Rendering/DrawElements.h"
#include "SlateOptMacros.h"
#include "Styling/CoreStyle.h"
#include "UI/InventoryUISettings.h"
#include "UI/Slate/PowerGridOverlay.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

BEGIN_SLATE_FUNCTION_BUILD_OPTIMIZATION

void SInventoryGridItem::Construct(const FArguments& InArgs)
{
	SetVisibility(EVisibility::HitTestInvisible);

	HexSize = InArgs._HexSize;

	// The slot is the hex's bounding box; the icon sits in its centre, over the underlay (LootGeneration R11).
	const TAttribute<FOptionalSize> Side = TAttribute<FOptionalSize>::CreateLambda([this]() { return FOptionalSize(GetIconSize()); });
	ChildSlot
	.HAlign(HAlign_Center)
	.VAlign(VAlign_Center)
	[
		SNew(SBox)
		.WidthOverride(Side)
		.HeightOverride(Side)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SScaleBox)
				.Stretch(EStretch::ScaleToFit)
				[
					SAssignNew(IconBrushWidget, SImage)
					.Image(&IconBrush)
				]
			]
			+ SOverlay::Slot()
			.HAlign(HAlign_Right)
			.VAlign(VAlign_Bottom)
			[
				SNew(SBorder)
				.BorderImage(HudStyle::WhiteBrush())
				.BorderBackgroundColor(HudStyle::Color(EHudColor::Panel))
				.Padding_Lambda([this]() { return FMargin(FInventoryCellMetrics(HexSize).GetLineThickness()); })
				.Visibility_Lambda([this]() { return GetCountText().IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
				[
					SNew(STextBlock)
					.Text(this, &SInventoryGridItem::GetCountText)
					.Font_Lambda([this]() { return FInventoryCellMetrics(HexSize).GetLabelFont(); })
					.ColorAndOpacity(HudStyle::Color(EHudColor::Text))
				]
			]
		]
	];
}

END_SLATE_FUNCTION_BUILD_OPTIMIZATION

void SInventoryGridItem::SetIcon(const FSlateBrush& InIconBrush)
{
	IconBrush = InIconBrush;
	IconBrushWidget->SetImage(&IconBrush);
	IconBrushWidget->SetVisibility(IconBrush.GetResourceObject() ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
}

void SInventoryGridItem::SetHexSize(const float InHexSize)
{
	HexSize = InHexSize;
	Invalidate(EInvalidateWidgetReason::Layout);
}

float SInventoryGridItem::GetIconSize() const
{
	return FInventoryCellMetrics(HexSize).GetIconSize(Underlay.IsSet());
}

void SInventoryGridItem::SetDescription(const FText& InDescription)
{
	// Shown by the item info panel, not on the grid.
}

void SInventoryGridItem::SetCount(int32 InCount)
{
	Count = InCount;
	Invalidate(EInvalidateWidgetReason::Layout);
}

FText SInventoryGridItem::GetCountText() const
{
	return Count > 1 ? FText::AsNumber(Count) : FText::GetEmpty();
}

void SInventoryGridItem::SetRarity(const TOptional<FItemRarityDisplay>& InRarity)
{
	FrameColor = InRarity ? TOptional<FLinearColor>(InRarity->Color) : TOptional<FLinearColor>();
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SInventoryGridItem::SetUnderlay(const TOptional<FItemUnderlay>& InUnderlay)
{
	if (Underlay != InUnderlay)
	{
		Underlay = InUnderlay;
		Invalidate(EInvalidateWidgetReason::Layout); // the icon inset depends on it
	}
}

namespace InventoryGridItemPaint
{
	float HexSizeOf(const FVector2D& Size)
	{
		return FMath::Min(Size.Y * 0.5f, Size.X / UE_SQRT_3);
	}

	/** Spokes from the centre to every open face: the same picture for every item with the same faces. */
	void PaintUnderlay(const FItemUnderlay& Underlay, const FGeometry& Geometry, FSlateWindowElementList& Elements, const int32 Layer)
	{
		const FVector2D Size = Geometry.GetLocalSize();
		const float HexSize = HexSizeOf(Size);
		const FLinearColor Color = Underlay.bPowered ? PowerGridOverlay::PoweredColor() : PowerGridOverlay::UnpoweredColor();
		for (int32 Index = 0; Index < HexFaces::Num; ++Index)
		{
			const EHexFace Face = HexFaces::FromIndex(Index);
			if (HexFaces::IsOpen(Underlay.OpenFaces, Face))
			{
				const TPair<FVector2D, FVector2D> Spoke = PowerGridOverlay::GetFaceSpoke(Size * 0.5f, HexSize, Face);
				FSlateDrawElement::MakeLines(Elements, Layer, Geometry.ToPaintGeometry(), { Spoke.Key, Spoke.Value },
					ESlateDrawEffect::None, Color, false, HexSize * UInventoryUISettings::Get().SpokeWidth);
			}
		}
	}

	/** Closed outline of the pointy-top hex inscribed in Size, inset by Inset. */
	TArray<FVector2D> HexOutline(const FVector2D& Size, const float Inset)
	{
		const FVector2D Center = Size * 0.5f;
		const float Radius = HexSizeOf(Size) - Inset;
		TArray<FVector2D> Points;
		for (int32 Corner = 0; Corner <= HexFaces::Num; ++Corner)
		{
			const double Angle = FMath::DegreesToRadians(HexFaces::StepDegrees * Corner - HexFaces::StepDegrees / 2.0);
			Points.Add(Center + Radius * FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)));
		}
		return Points;
	}
}

int32 SInventoryGridItem::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, const int32 LayerId, const FWidgetStyle& InWidgetStyle, const bool bParentEnabled) const
{
	using namespace InventoryGridItemPaint;
	if (Underlay)
	{
		PaintUnderlay(*Underlay, AllottedGeometry, OutDrawElements, LayerId);
	}
	if (FrameColor)
	{
		const float FrameThickness = FInventoryCellMetrics(HexSize).GetLineThickness();
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(),
			HexOutline(AllottedGeometry.GetLocalSize(), FrameThickness), ESlateDrawEffect::None, *FrameColor, true, FrameThickness);
	}
	return SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId + 1, InWidgetStyle, bParentEnabled);
}
