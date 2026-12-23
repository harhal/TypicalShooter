#include "UI/Slate/ContainerCaption.h"

#include "UI/Style/HudStyle.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SContainerCaption::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(SVerticalBox)

		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SAssignNew(TitleText, STextBlock)
			.Font(HudStyle::Font(EHudFont::Heading))
			.ColorAndOpacity(HudStyle::Color(EHudColor::Interactive))
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.f, HudStyle::Space(EHudSpace::Line), 0.f, 0.f))
		[
			SAssignNew(DetailText, STextBlock)
			.Font(HudStyle::Font(EHudFont::Body))
			.ColorAndOpacity(HudStyle::Color(EHudColor::Text))
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.f, HudStyle::Space(EHudSpace::Line), 0.f, HudStyle::Space(EHudSpace::Group)))
		[
			SAssignNew(HintText, STextBlock)
			.Font(HudStyle::Font(EHudFont::Small))
			.ColorAndOpacity(HudStyle::Color(EHudColor::TextDim))
			.AutoWrapText(true)
		]
	];
	SetCaption(FItemsContainerCaption());
}

void SContainerCaption::SetCaption(const FItemsContainerCaption& Caption)
{
	SetLine(*TitleText, Caption.Title);
	SetLine(*DetailText, Caption.Detail);
	SetLine(*HintText, Caption.Hint);
	SetVisibility(Caption.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
}

void SContainerCaption::SetLine(STextBlock& Line, const FText& Text)
{
	Line.SetText(Text);
	Line.SetVisibility(Text.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
}
