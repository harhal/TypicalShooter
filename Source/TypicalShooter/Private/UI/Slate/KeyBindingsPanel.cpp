#include "UI/Slate/KeyBindingsPanel.h"

#include "Styling/CoreStyle.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SKeyBindingsPanel::Construct(const FArguments& InArgs)
{
	GetBindings = InArgs._GetBindings;
	OnRebind = InArgs._OnRebind;
	OnReset = InArgs._OnReset;
	OnClose = InArgs._OnClose;
	Frame = HudStyle::FrameBrush(EHudColor::Frame);

	TSharedRef<SHorizontalBox> Buttons = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0.f, 0.f, HudStyle::Space(EHudSpace::Block), 0.f))
		[
			MakeButton(HudStyle::Get().KeyBindingsReset, [this] { Reset(); })
		];
	if (OnClose)
	{
		Buttons->AddSlot().AutoWidth()[MakeButton(HudStyle::Get().KeyBindingsClose, [this] { OnClose(); })];
	}

	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(HudStyle::WhiteBrush())
		.BorderBackgroundColor(HudStyle::Color(EHudColor::Panel).CopyWithNewOpacity(HudStyle::Get().KeyBindingsOpacity))
		.Padding(0.f)
		[
		SNew(SBorder)
		.BorderImage(&Frame)
		.Padding(HudStyle::FramePadding())
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock)
				.Text(HudStyle::Get().KeyBindingsTitle)
				.Font(HudStyle::Font(EHudFont::Heading))
				.ColorAndOpacity(HudStyle::Color(EHudColor::Interactive))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, HudStyle::Space(EHudSpace::Line), 0.f, HudStyle::Space(EHudSpace::Block)))
			[
				SNew(STextBlock)
				.Text(HudStyle::Get().KeyBindingsHint)
				.Font(HudStyle::Font(EHudFont::Small))
				.ColorAndOpacity(HudStyle::Color(EHudColor::TextDim))
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SAssignNew(Rows, SVerticalBox)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, HudStyle::Space(EHudSpace::Buttons), 0.f, 0.f))
			[
				Buttons
			]
		]
		]
	];
	Refresh();
}

void SKeyBindingsPanel::Refresh()
{
	Bindings = GetBindings ? GetBindings() : TArray<FGameInputBinding>();
	KeyTexts.Reset();
	Rows->ClearChildren();
	FString Category;
	for (const FGameInputBinding& Binding : Bindings)
	{
		if (Binding.Category.ToString() != Category)
		{
			Category = Binding.Category.ToString();
			Rows->AddSlot().AutoHeight().Padding(FMargin(0.f, HudStyle::Space(EHudSpace::Group), 0.f, HudStyle::Space(EHudSpace::Line)))
			[
				SNew(STextBlock)
				.Text(Binding.Category)
				.Font(HudStyle::Font(EHudFont::Small))
				.ColorAndOpacity(HudStyle::Color(EHudColor::Player))
			];
		}
		Rows->AddSlot().AutoHeight().Padding(FMargin(0.f, 1.f))[MakeRow(Binding)];
	}
	UpdateKeyTexts();
}

TSharedRef<SWidget> SKeyBindingsPanel::MakeRow(const FGameInputBinding& Binding)
{
	TSharedPtr<STextBlock>& KeyText = KeyTexts.Add(Binding.Action);
	const FName Action = Binding.Action;
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(Binding.DisplayName)
			.Font(HudStyle::Font(EHudFont::Body))
			.ColorAndOpacity(HudStyle::Color(EHudColor::Text))
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(HudStyle::Space(EHudSpace::Column), 0.f, 0.f, 0.f))
		[
			SNew(SBox)
			.MinDesiredWidth(HudStyle::Get().KeyBindingsKeyWidth)
			[
				SNew(SButton)
				.ButtonColorAndOpacity(HudStyle::Color(EHudColor::Panel))
				.HAlign(HAlign_Center)
				.OnClicked_Lambda([this, Action]
				{
					StartListening(Action);
					return FReply::Handled().SetUserFocus(SharedThis(this));
				})
				[
					SAssignNew(KeyText, STextBlock)
					.Font(HudStyle::Font(EHudFont::Body))
					.ColorAndOpacity(HudStyle::Color(EHudColor::Interactive))
				]
			]
		];
}

TSharedRef<SWidget> SKeyBindingsPanel::MakeButton(const FText& Label, TFunction<void()> OnClicked) const
{
	return SNew(SButton)
		.ButtonColorAndOpacity(HudStyle::Color(EHudColor::Panel))
		.OnClicked_Lambda([OnClicked]
		{
			OnClicked();
			return FReply::Handled();
		})
		[
			SNew(STextBlock)
			.Text(Label)
			.Font(HudStyle::Font(EHudFont::Body))
			.ColorAndOpacity(HudStyle::Color(EHudColor::Interactive))
		];
}

void SKeyBindingsPanel::StartListening(const FName Action)
{
	ListeningAction = KeyTexts.Contains(Action) ? Action : NAME_None;
	UpdateKeyTexts();
}

void SKeyBindingsPanel::StopListening()
{
	ListeningAction = NAME_None;
	UpdateKeyTexts();
}

void SKeyBindingsPanel::Reset()
{
	ListeningAction = NAME_None;
	if (OnReset)
	{
		OnReset();
	}
	Refresh();
}

FText SKeyBindingsPanel::GetKeyText(const FName Action) const
{
	const TSharedPtr<STextBlock>* Text = KeyTexts.Find(Action);
	return Text && Text->IsValid() ? (*Text)->GetText() : FText::GetEmpty();
}

FText SKeyBindingsPanel::GetListeningText()
{
	return HudStyle::Get().KeyBindingsListening;
}

void SKeyBindingsPanel::UpdateKeyTexts()
{
	for (const FGameInputBinding& Binding : Bindings)
	{
		if (const TSharedPtr<STextBlock>* Text = KeyTexts.Find(Binding.Action))
		{
			(*Text)->SetText(Binding.Action == ListeningAction ? GetListeningText() : Binding.Key.GetDisplayName());
		}
	}
}

bool SKeyBindingsPanel::Capture(const FKey& Key)
{
	if (ListeningAction.IsNone())
	{
		return false;
	}
	if (Key == EKeys::Escape)
	{
		StopListening();
	}
	else if (GameInputBindings::CanBindKey(Key))
	{
		const FName Action = ListeningAction;
		ListeningAction = NAME_None;
		if (OnRebind)
		{
			OnRebind(Action, Key);
		}
		Refresh();
	}
	// Anything else (gamepad, axes) is swallowed while listening.
	return true;
}

FReply SKeyBindingsPanel::OnPreviewKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	return Capture(InKeyEvent.GetKey()) ? FReply::Handled() : FReply::Unhandled();
}

FReply SKeyBindingsPanel::OnPreviewMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	return Capture(MouseEvent.GetEffectingButton()) ? FReply::Handled() : FReply::Unhandled();
}
