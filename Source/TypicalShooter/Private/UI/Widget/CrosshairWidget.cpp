#include "UI/Widget/CrosshairWidget.h"

#include "UI/Style/HudStyle.h"

FLinearColor UCrosshairWidget::GetColor() const
{
	return HudStyle::Color(EHudColor::Player);
}

void UCrosshairWidget::ReleaseSlateResources(const bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	Crosshair.Reset();
}

TSharedRef<SWidget> UCrosshairWidget::RebuildWidget()
{
	Crosshair = SNew(SPixelCrosshair)
		.Shape(Shape)
		.Color(GetColor());
	return Crosshair.ToSharedRef();
}
