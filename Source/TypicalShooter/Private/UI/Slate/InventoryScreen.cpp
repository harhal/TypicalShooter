#include "UI/Slate/InventoryScreen.h"

#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SCanvas.h"

namespace InventoryScreenPaint
{
	constexpr float DimOpacity = 0.8f;
	constexpr float PanelOpacity = 0.85f;
	constexpr float OutlineThickness = 2.f;

	/** Triangle fan from the first point (see FInventoryScreenLayout::GetPanel). */
	void FillPolygon(const TArray<FVector2D>& Points, const FLinearColor& LinearColor, const FGeometry& Geometry,
		FSlateWindowElementList& Elements, const int32 Layer)
	{
		const FSlateBrush* Brush = FCoreStyle::Get().GetBrush("GenericWhiteBox"); // "WhiteBrush" has no texture to draw with
		const FSlateResourceHandle Handle = FSlateApplication::Get().GetRenderer()->GetResourceHandle(*Brush);
		if (!Handle.IsValid())
		{
			return;
		}
		const FColor Color = LinearColor.ToFColor(true);
		TArray<FSlateVertex> Vertices;
		TArray<SlateIndex> Indices;
		for (int32 Index = 0; Index < Points.Num(); ++Index)
		{
			Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Geometry.GetAccumulatedRenderTransform(),
				FVector2f(Points[Index]), FVector2f(0.5f, 0.5f), Color));
			if (Index > 1)
			{
				Indices.Append({0, static_cast<SlateIndex>(Index - 1), static_cast<SlateIndex>(Index)});
			}
		}
		FSlateDrawElement::MakeCustomVerts(Elements, Layer, Handle, Vertices, Indices, nullptr, 0, 0);
	}
}

void SInventoryScreen::Construct(const FArguments& InArgs)
{
	GridRadius = InArgs._GridRadius;
	ContainerShown = InArgs._ContainerShown;
	Layout = FInventoryScreenLayout::Make(FVector2D(1920.f, 1080.f), GridRadius.Get());

	// Clicks beside the parts go on to the game viewport: the right mouse button is a game input action (R-S9).
	SetVisibility(EVisibility::SelfHitTestInvisible);
	ChildSlot
	[
		SAssignNew(Canvas, SCanvas)
		.Visibility(EVisibility::SelfHitTestInvisible)
	];
	using FLayout = FInventoryScreenLayout;
	Place([](const FLayout& L) { return L.Grid.ExtendBy(FMargin(1.f)); }, InArgs._Grid.Widget); // rounding must not shrink the hexes
	Place([](const FLayout& L) { return L.GetContent(EInventoryPanel::Item); }, InArgs._Item.Widget);
	Place([](const FLayout& L) { return L.GetContent(EInventoryPanel::Character); }, InArgs._Character.Widget);
	Place([](const FLayout& L) { return L.GetContent(EInventoryPanel::Container); }, InArgs._Container.Widget, true);
	Place([](const FLayout& L) { return L.GetContent(EInventoryPanel::Stats); }, InArgs._Stats.Widget);
	Place([](const FLayout& L) { return L.TakeAll; }, InArgs._TakeAll.Widget, true);
	Place([](const FLayout& L) { return L.Destroy; }, InArgs._Destroy.Widget);
	Place([](const FLayout& L) { return L.Hints; }, InArgs._Hints.Widget);
}

void SInventoryScreen::Place(FRectGetter GetRect, const TSharedRef<SWidget>& Content, const bool bContainerPart)
{
	const TSharedRef<SBox> Box = SNew(SBox)
		.Visibility(EVisibility::SelfHitTestInvisible)
		.Clipping(EWidgetClipping::ClipToBounds)
		[
			Content
		];
	if (bContainerPart)
	{
		Box->SetVisibility(TAttribute<EVisibility>::CreateSP(this, &SInventoryScreen::GetContainerPartVisibility));
	}
	Canvas->AddSlot()
	.Position(TAttribute<FVector2D>::CreateSPLambda(this, [this, GetRect]() { return FVector2D(GetRect(Layout).GetTopLeft()); }))
	.Size(TAttribute<FVector2D>::CreateSPLambda(this, [this, GetRect]() { return FVector2D(GetRect(Layout).GetSize()); }))
	[
		Box
	];
}

EVisibility SInventoryScreen::GetContainerPartVisibility() const
{
	return ContainerShown.Get() ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed;
}

void SInventoryScreen::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	const FVector2D Size = AllottedGeometry.GetLocalSize();
	if (Size.GetMin() > 0.0)
	{
		Layout = FInventoryScreenLayout::Make(Size, GridRadius.Get());
	}
}

int32 SInventoryScreen::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, const int32 LayerId, const FWidgetStyle& InWidgetStyle, const bool bParentEnabled) const
{
	using namespace InventoryScreenPaint;
	const FLinearColor Fill = HudStyle::Color(EHudColor::Panel);
	FSlateDrawElement::MakeBox(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(),
		FCoreStyle::Get().GetBrush("WhiteBrush"), ESlateDrawEffect::None, Fill.CopyWithNewOpacity(DimOpacity));
	for (int32 Index = 0; Index < static_cast<int32>(EInventoryPanel::Count); ++Index)
	{
		const EInventoryPanel Panel = static_cast<EInventoryPanel>(Index);
		if (Panel == EInventoryPanel::Container && !ContainerShown.Get())
		{
			continue;
		}
		TArray<FVector2D> Outline = Layout.GetPanel(Panel);
		FillPolygon(Outline, Fill.CopyWithNewOpacity(PanelOpacity), AllottedGeometry, OutDrawElements, LayerId + 1);
		Outline.Add(FVector2D(Outline[0]));
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 2, AllottedGeometry.ToPaintGeometry(), Outline,
			ESlateDrawEffect::None, HudStyle::Color(EHudColor::Frame), false, OutlineThickness);
	}
	return SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId + 3, InWidgetStyle, bParentEnabled);
}
