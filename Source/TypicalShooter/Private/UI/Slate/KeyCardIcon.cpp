#include "UI/Slate/KeyCardIcon.h"

#include "UI/Style/HudStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"

void SKeyCardIcon::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(InArgs._PanelBrush ? InArgs._PanelBrush : FStyleDefaults::GetNoBrush())
		.Padding(HudStyle::FramePadding())
		[
			SNew(SImage).Image(InArgs._IconBrush ? InArgs._IconBrush : FStyleDefaults::GetNoBrush())
		]
	];
	SetHasKeyCard(false);
}

void SKeyCardIcon::SetHasKeyCard(const bool bHasKeyCard)
{
	SetVisibility(bHasKeyCard ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
}
