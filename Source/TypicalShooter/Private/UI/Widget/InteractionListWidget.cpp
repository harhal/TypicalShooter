#include "UI/Widget/InteractionListWidget.h"

#include "Components/PanelWidget.h"
#include "TypicalShooter.h"
#include "InteractionComponent.h"
#include "Interaction/InteractionHighlight.h"
#include "Interaction/InteractionListLayout.h"
#include "TypicalShooterCharacter.h"
#include "TypicalShooterPlayerController.h"
#include "UI/Widget/InteractionListRowWidget.h"

namespace InteractionListScroll
{
	/** Rows the list moved when the selection went from Old to New (new index - old index); 0 when unknown. */
	int32 SelectionShift(const UInteractionComponent* Interaction, const AActor* Old, const AActor* New)
	{
		if (!Interaction || !Old || !New)
		{
			return 0;
		}
		const int32 OldIndex = Interaction->GetCandidates().IndexOfByKey(Old);
		return OldIndex == INDEX_NONE ? 0 : Interaction->GetSelectedIndex() - OldIndex;
	}

	/** Moves Offset (rows) linearly to 0, one row per AnimTime. */
	float Settle(const float Offset, const float DeltaTime, const float AnimTime)
	{
		return AnimTime > 0.f ? FMath::FInterpConstantTo(Offset, 0.f, DeltaTime, 1.f / AnimTime) : 0.f;
	}
}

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

	// R6: after the selection moved, the rows start where they were and slide into place.
	const UInteractionComponent* Interaction = IsInventoryOpened() ? nullptr : FindInteraction();
	AActor* Selected = Interaction ? Interaction->GetSelectedCandidate() : nullptr;
	if (Selected != LastSelected.Get())
	{
		const int32 Shift = InteractionListScroll::SelectionShift(Interaction, LastSelected.Get(), Selected);
		ScrollOffset = FMath::Clamp(ScrollOffset + Shift, -static_cast<float>(VisibleSlots), static_cast<float>(VisibleSlots));
		// R8: the outline follows the selection (none while the list is empty or the inventory is open).
		InteractionHighlight::Apply(LastSelected.Get(), false);
		InteractionHighlight::Apply(Selected, true);
		LastSelected = Selected;
	}
	ScrollOffset = InteractionListScroll::Settle(ScrollOffset, InDeltaTime, ScrollAnimTime);
	if (Rows && !RowWidgets.IsEmpty())
	{
		Rows->SetRenderTranslation(FVector2D(0.f, ScrollOffset * RowWidgets[0]->GetDesiredSize().Y));
	}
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
