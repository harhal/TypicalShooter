#include "UI/Style/HudBar.h"

#include "Brushes/SlateColorBrush.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Notifications/SProgressBar.h"

void FHudBarStyle::Init()
{
	Bar = FProgressBarStyle()
		.SetBackgroundImage(FSlateColorBrush(HudStyle::Color(EHudColor::Panel)))
		.SetFillImage(FSlateColorBrush(FLinearColor::White))
		.SetMarqueeImage(FSlateColorBrush(FLinearColor::White));
	Frame = FSlateColorBrush(HudStyle::Color(EHudColor::Frame));
}

TSharedRef<SWidget> HudBar::Make(const FHudBarStyle& Style, const FVector2D Size, const float FrameWidth,
	TAttribute<TOptional<float>> Percent, TAttribute<FSlateColor> Color)
{
	return SNew(SBorder)
		.BorderImage(&Style.Frame)
		.Padding(FrameWidth)
		[
			SNew(SBox)
			.WidthOverride(Size.X)
			.HeightOverride(Size.Y)
			[
				SNew(SProgressBar)
				.Style(&Style.Bar)
				.BarFillType(EProgressBarFillType::LeftToRight)
				.Percent(MoveTemp(Percent))
				.FillColorAndOpacity(MoveTemp(Color))
			]
		];
}
