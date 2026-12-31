#include "UI/ItemGrid/ItemArrowsLayer.h"

#include "UI/InventoryCellMetrics.h"
#include "UI/ItemGrid/ItemCellArt.h"
#include "UI/ItemGrid/ItemCellPainter.h"
#include "UI/ItemGrid/ItemCellSettings.h"

void SItemArrowsLayer::Construct(const FArguments& InArgs)
{
	SetVisibility(EVisibility::HitTestInvisible);
	Art = FItemCellArt::Get();
}

void SItemArrowsLayer::SetDisplay(const FItemGridDisplay& Display, const float InHexSize)
{
	HexSize = InHexSize;
	Arrows.SetDisplay(Display);
	Invalidate(EInvalidateWidgetReason::Paint);
	if (Arrows.IsMoving() && !Moving.IsValid())
	{
		Moving = RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateSP(this, &SItemArrowsLayer::Move));
	}
}

EActiveTimerReturnType SItemArrowsLayer::Move(const double CurrentTime, const float DeltaTime)
{
	Invalidate(EInvalidateWidgetReason::Paint);
	return Arrows.Advance(DeltaTime, UItemCellSettings::Get().ArrowTime) ? EActiveTimerReturnType::Continue : EActiveTimerReturnType::Stop;
}

int32 SItemArrowsLayer::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, const int32 LayerId, const FWidgetStyle& InWidgetStyle, const bool bParentEnabled) const
{
	const float Opacity = InWidgetStyle.GetColorAndOpacityTint().A;
	const FItemCellPainter Bright{ *Art, AllottedGeometry, OutDrawElements, HexSize, Opacity };
	const FItemCellPainter Dim{ *Art, AllottedGeometry, OutDrawElements, HexSize, Opacity * UItemCellSettings::Get().IdleOpacity };
	for (const FItemPortArrow& Arrow : Arrows.Get())
	{
		const FVector2D Center = FInventoryCellMetrics(HexSize).GetCellCenter(Arrow.Location, AllottedGeometry.GetLocalSize());
		(Arrow.bIdle ? Dim : Bright).PaintArrow(Center, Arrow.Face, Arrow.Takes, Arrow.Extension, LayerId);
	}
	return LayerId + 1;
}
