#include "UI/Widget/InteractionListRowWidget.h"

#include "Components/TextBlock.h"

void UInteractionListRowWidget::ShowEntry(const FText& Name, const bool bSelected, const float Opacity)
{
	SetVisibility(ESlateVisibility::HitTestInvisible);
	SetRenderOpacity(Opacity);
	if (NameText)
	{
		NameText->SetText(Name);
	}
	if (KeyHint)
	{
		KeyHint->SetVisibility(bSelected ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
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

bool UInteractionListRowWidget::IsKeyHintShown() const
{
	return IsEntryShown() && KeyHint && KeyHint->GetVisibility() != ESlateVisibility::Hidden
		&& KeyHint->GetVisibility() != ESlateVisibility::Collapsed;
}
