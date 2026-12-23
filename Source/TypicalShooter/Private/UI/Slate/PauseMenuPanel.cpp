#include "UI/Slate/PauseMenuPanel.h"

#include "GameLoop/GameLoopSettings.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SPauseMenu::Construct(const FArguments& InArgs)
{
	OnHovered = InArgs._OnHovered;
	OnClicked = InArgs._OnClicked;
	ItemsFrame = HudStyle::FrameBrush(EHudColor::Frame);
	DangerFrame = HudStyle::FrameBrush(EHudColor::Danger);
	RowStyle = FButtonStyle()
		.SetNormal(FSlateNoResource())
		.SetHovered(FSlateNoResource())
		.SetPressed(FSlateNoResource())
		.SetNormalPadding(FMargin(0.f))
		.SetPressedPadding(FMargin(0.f));
	ChildSlot
	.HAlign(HAlign_Center)
	.VAlign(VAlign_Center)
	[
		SAssignNew(Panel, SBorder)
		.BorderImage(&ItemsFrame)
		.Padding(HudStyle::FramePadding() * HudStyle::Get().DialogPadding)
	];
}

void SPauseMenu::SetState(const FPauseMenuState& State)
{
	ShownTexts.Reset();
	const bool bConfirm = State.Page == EPauseMenuPage::ConfirmClockOut;
	Panel->SetBorderImage(bConfirm ? &DangerFrame : &ItemsFrame);
	Panel->SetContent(bConfirm ? MakeConfirm() : MakeItems(State));
}

TSharedRef<SWidget> SPauseMenu::MakeText(const FText& Text, const EHudFont Font, const EHudColor Color)
{
	ShownTexts.Add(Text);
	return SNew(STextBlock).Font(HudStyle::Font(Font)).ColorAndOpacity(HudStyle::Color(Color)).Text(Text);
}

TSharedRef<SWidget> SPauseMenu::MakeItems(const FPauseMenuState& State)
{
	const TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	Box->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, HudStyle::Space(EHudSpace::Section))
	[
		MakeText(PauseMenuTexts::Title(), EHudFont::Heading, EHudColor::Text)
	];
	for (int32 Index = 0; Index < State.Items.Num(); ++Index)
	{
		const EPauseMenuItem Item = State.Items[Index];
		const bool bSelected = Index == State.Selected;
		const FText Label = bSelected
			? FText::Format(GetDefault<UGameLoopSettings>()->SelectedItemFormat, PauseMenuTexts::Label(Item))
			: PauseMenuTexts::Label(Item);
		Box->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, HudStyle::Space(EHudSpace::Row))
		[
			SNew(SButton)
			.ButtonStyle(&RowStyle)
			.OnHovered_Lambda([this, Item] { OnHovered.ExecuteIfBound(Item); })
			.OnClicked_Lambda([this, Item] { OnClicked.ExecuteIfBound(Item); return FReply::Handled(); })
			[
				MakeText(Label, EHudFont::Body, bSelected ? EHudColor::Interactive : EHudColor::Text)
			]
		];
	}
	Box->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, HudStyle::Space(EHudSpace::Section), 0.f, 0.f)
	[
		MakeText(PauseMenuTexts::ItemsHints(), EHudFont::Small, EHudColor::TextDim)
	];
	return Box;
}

TSharedRef<SWidget> SPauseMenu::MakeConfirm()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			MakeText(PauseMenuTexts::ConfirmTitle(), EHudFont::Heading, EHudColor::Text)
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, HudStyle::Space(EHudSpace::Buttons))
		[
			MakeText(PauseMenuTexts::ConfirmWarning(), EHudFont::Body, EHudColor::Danger)
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			MakeText(PauseMenuTexts::ConfirmHints(), EHudFont::Small, EHudColor::Interactive)
		];
}
