#include "UI/Widget/InteractionListWidget.h"

#include "Components/PanelWidget.h"
#include "TypicalShooter.h"
#include "InteractionComponent.h"
#include "Interaction/InteractionListLayout.h"
#include "TypicalShooterCharacter.h"
#include "TypicalShooterPlayerController.h"
#include "UI/Widget/InteractionListRowWidget.h"

void UInteractionListWidget::NativeConstruct()
{
	Super::NativeConstruct();
	CreateRows();
	Refresh();
}

void UInteractionListWidget::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	Refresh();
}

void UInteractionListWidget::CreateRows()
{
	if (!RowWidgets.IsEmpty())
	{
		return;
	}
	if (!Rows || !RowClass)
	{
		UE_LOG(LogTypicalShooter, Warning, TEXT("%s: no rows created (Rows panel %s, RowClass %s)"), *GetName(),
			Rows ? TEXT("bound") : TEXT("missing"), RowClass ? *RowClass->GetName() : TEXT("not set"));
		return;
	}
	Rows->ClearChildren();
	for (int32 Index = 0; Index < VisibleSlots; ++Index)
	{
		UInteractionListRowWidget* Row = CreateWidget<UInteractionListRowWidget>(this, RowClass);
		Rows->AddChild(Row);
		Row->ShowEmpty();
		RowWidgets.Add(Row);
	}
}

void UInteractionListWidget::Refresh()
{
	const UInteractionComponent* Interaction = FindInteraction();
	const bool bShow = Interaction && !IsInventoryOpened();
	const TArray<TWeakObjectPtr<AActor>> NoCandidates;
	const TArray<TWeakObjectPtr<AActor>>& Candidates = bShow ? Interaction->GetCandidates() : NoCandidates;
	const int32 SelectedIndex = bShow ? Interaction->GetSelectedIndex() : INDEX_NONE;

	InteractionListLayout::FParams Params;
	Params.VisibleSlots = RowWidgets.Num();
	Params.SelectedSlot = SelectedSlot;
	Params.EdgeSlotOpacity = EdgeSlotOpacity;
	const TArray<InteractionListLayout::FSlot> Slots = InteractionListLayout::Build(Params, Candidates.Num(), SelectedIndex);

	for (int32 Index = 0; Index < RowWidgets.Num(); ++Index)
	{
		const InteractionListLayout::FSlot& RowSlot = Slots[Index];
		AActor* Candidate = RowSlot.IsEmpty() ? nullptr : Candidates[RowSlot.ItemIndex].Get();
		if (Candidate)
		{
			RowWidgets[Index]->ShowEntry(UInteractionComponent::GetCandidateName(Candidate), RowSlot.bSelected, RowSlot.Opacity);
		}
		else
		{
			RowWidgets[Index]->ShowEmpty();
		}
	}
}

UInteractionComponent* UInteractionListWidget::FindInteraction() const
{
	const APlayerController* Player = GetOwningPlayer();
	const ATypicalShooterCharacter* Character = Player ? Cast<ATypicalShooterCharacter>(Player->GetPawn()) : nullptr;
	return Character ? Character->GetInteractionComponent() : nullptr;
}

bool UInteractionListWidget::IsInventoryOpened() const
{
	const ATypicalShooterPlayerController* Player = Cast<ATypicalShooterPlayerController>(GetOwningPlayer());
	return Player && Player->IsInventoryOpened();
}
