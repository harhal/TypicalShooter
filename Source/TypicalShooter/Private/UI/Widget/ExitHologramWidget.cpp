#include "UI/Widget/ExitHologramWidget.h"

#include "Engine/Texture2D.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"

namespace ExitHologramWidget
{
	/** Holograms are see-through. */
	constexpr float Opacity = 0.85f;
}

void UExitHologramWidget::SetContent(UTexture2D* InIcon, const FLinearColor& InColor)
{
	Icon = InIcon;
	Color = InColor;
	UpdateSlate();
}

void UExitHologramWidget::ReleaseSlateResources(const bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	Image.Reset();
	Frame.Reset();
}

TSharedRef<SWidget> UExitHologramWidget::RebuildWidget()
{
	FrameBrush = HudStyle::FrameBrush(EHudColor::Text);
	SAssignNew(Frame, SBorder)
		.BorderImage(&FrameBrush)
		.Padding(12.f)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SAssignNew(Image, SImage)
			.Image(&IconBrush)
		];
	UpdateSlate();
	return Frame.ToSharedRef();
}

void UExitHologramWidget::UpdateSlate()
{
	IconBrush.SetResourceObject(Icon);
	IconBrush.ImageSize = IconSize;
	const FLinearColor Tint = Color.CopyWithNewOpacity(ExitHologramWidget::Opacity);
	if (Image)
	{
		Image->SetColorAndOpacity(Tint);
		Image->SetImage(&IconBrush);
	}
	if (Frame)
	{
		Frame->SetBorderBackgroundColor(Tint);
	}
}
