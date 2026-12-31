#include "UI/Widget/InteractionListRowWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"
#include "Interaction/InteractionKeyHint.h"
#include "UI/Style/HudColors.h"

namespace InteractionListRow
{
	/** The text block Name inside the key hint widget (BP_KeyHint), if any. */
	UTextBlock* FindKeyText(UWidget* KeyHint, const FName Name)
	{
		const UUserWidget* HintWidget = Cast<UUserWidget>(KeyHint);
		return HintWidget && HintWidget->WidgetTree ? HintWidget->WidgetTree->FindWidget<UTextBlock>(Name) : nullptr;
	}
}

void UInteractionListRowWidget::ShowEntry(const FText& Name, const TOptional<FLinearColor>& Color, const bool bSelected, const float Opacity)
{
	SetVisibility(ESlateVisibility::HitTestInvisible);
	SetRenderOpacity(Opacity);
	if (NameText)
	{
		NameText->SetText(Name);
		NameText->SetColorAndOpacity(FSlateColor(Color.Get(HudColors::ForInteractionRow(bSelected))));
	}
	if (KeyHint)
	{
		KeyHint->SetVisibility(bSelected ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	}
	if (UTextBlock* KeyText = bSelected ? InteractionListRow::FindKeyText(KeyHint, KeyTextName) : nullptr)
	{
		KeyText->SetText(InteractionKeyHint::Label(InteractionKeyHint::LastUsedDevice(GetOwningPlayer())));
	}
}

void UInteractionListRowWidget::ShowEmpty()
{
	SetVisibility(ESlateVisibility::Hidden);
}

bool UInteractionListRowWidget::IsEntryShown() const
{
	return GetVisibility() != ESlateVisibility::Hidden && GetVisibility() != ESlateVisibility::Collapsed;
}

FText UInteractionListRowWidget::GetShownName() const
{
	return NameText ? NameText->GetText() : FText::GetEmpty();
}

FLinearColor UInteractionListRowWidget::GetShownColor() const
{
	return NameText ? NameText->GetColorAndOpacity().GetSpecifiedColor() : FLinearColor::Transparent;
}

bool UInteractionListRowWidget::IsKeyHintShown() const
{
	return IsEntryShown() && KeyHint && KeyHint->GetVisibility() != ESlateVisibility::Hidden
		&& KeyHint->GetVisibility() != ESlateVisibility::Collapsed;
}
