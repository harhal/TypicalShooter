#include "UI/Slate/InventoryScreen.h"

#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "UI/InventoryUISettings.h"
#include "UI/Slate/SlatePolygon.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SCanvas.h"

void SInventoryScreen::Construct(const FArguments& InArgs)
{
	GridRadius = InArgs._GridRadius;
	ContainerShown = InArgs._ContainerShown;
	Layout = FInventoryScreenLayout::Make(UInventoryUISettings::Get().DesignSize, GridRadius.Get(), ContainerShown.Get());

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
		Layout = FInventoryScreenLayout::Make(Size, GridRadius.Get(), ContainerShown.Get());
	}
}

int32 SInventoryScreen::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, const int32 LayerId, const FWidgetStyle& InWidgetStyle, const bool bParentEnabled) const
{
	const UInventoryUISettings& Settings = UInventoryUISettings::Get();
	const int32 PanelLayer = LayerId + 1;
	const int32 OutlineLayer = PanelLayer + 1;
	const int32 ContentLayer = OutlineLayer + 1;
	const FLinearColor Fill = HudStyle::Color(EHudColor::Panel);
	FSlateDrawElement::MakeBox(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(),
		HudStyle::WhiteBrush(), ESlateDrawEffect::None, Fill.CopyWithNewOpacity(Settings.DimOpacity));
	for (int32 Index = 0; Index < static_cast<int32>(EInventoryPanel::Count); ++Index)
	{
		const EInventoryPanel Panel = static_cast<EInventoryPanel>(Index);
		if (Panel == EInventoryPanel::Container && !ContainerShown.Get())
		{
			continue;
		}
		TArray<FVector2D> Outline = Layout.GetPanel(Panel);
		SlatePolygon::Fill(Outline, Fill.CopyWithNewOpacity(Settings.PanelOpacity), AllottedGeometry, OutDrawElements, PanelLayer);
		Outline.Add(FVector2D(Outline[0]));
		FSlateDrawElement::MakeLines(OutDrawElements, OutlineLayer, AllottedGeometry.ToPaintGeometry(), Outline,
			ESlateDrawEffect::None, HudStyle::Color(EHudColor::Frame), false, Settings.PanelOutline);
	}
	return SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, ContentLayer, InWidgetStyle, bParentEnabled);
}
