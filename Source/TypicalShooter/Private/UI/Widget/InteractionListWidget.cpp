#include "UI/Widget/InteractionListWidget.h"

#include "Components/PanelWidget.h"
#include "TypicalShooter.h"
#include "InteractionComponent.h"
#include "Interaction/InteractionListLayout.h"
#include "TypicalShooterCharacter.h"
#include "TypicalShooterPlayerController.h"
#include "Rendering/DrawElements.h"
#include "UI/Style/HudStyle.h"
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

	/** Offset (rows) moved linearly towards 0 for Elapsed seconds, one row per AnimTime. */
	float Settle(const float Offset, const float Elapsed, const float AnimTime)
	{
		return AnimTime > 0.f ? FMath::FInterpConstantTo(Offset, 0.f, Elapsed, 1.f / AnimTime) : 0.f;
	}
}

FSlateBrush UInteractionListWidget::MakeFrameBrush()
{
	FSlateBrush Brush = HudStyle::FrameBrush(EHudColor::Frame);
	Brush.DrawAs = ESlateBrushDrawType::Border;
	return Brush;
}

int32 UInteractionListWidget::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, const int32 LayerId, const FWidgetStyle& InWidgetStyle, const bool bParentEnabled) const
{
	int32 Layer = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
	if (bDrawFrame && bShowsTargets && !RowWidgets.IsEmpty())
	{
		const FSlateRect Rect = GetFrameRect();
		FSlateDrawElement::MakeBox(OutDrawElements, ++Layer,
			AllottedGeometry.ToPaintGeometry(Rect.GetSize2f(), FSlateLayoutTransform(Rect.GetTopLeft2f())), &FrameBrush,
			ESlateDrawEffect::None, FrameBrush.GetTint(InWidgetStyle) * InWidgetStyle.GetColorAndOpacityTint());
	}
	return Layer;
}

FSlateRect UInteractionListWidget::GetFrameRect() const
{
	// The rows stack from this widget's top left; children's cached geometry is not reliable here (it may lag a frame or
	// carry the slide), so the frame is sized from the rows' desired sizes and stays put while they slide (R6).
	FVector2D Size = FVector2D::ZeroVector;
	for (const UInteractionListRowWidget* Row : RowWidgets)
	{
		Size.X = FMath::Max(Size.X, static_cast<double>(Row->GetDesiredSize().X));
		Size.Y = FMath::Max(Size.Y, static_cast<double>(Row->GetDesiredSize().Y));
	}
	Size.Y *= RowWidgets.Num();
	return FSlateRect(-FVector2D(FramePadding), Size + FVector2D(FramePadding));
}

void UInteractionListWidget::NativeConstruct()
{
	Super::NativeConstruct();
	FrameBrush = MakeFrameBrush();
	CreateRows();
	FollowOwningPlayer();
	HandleListChanged();
}

void UInteractionListWidget::NativeDestruct()
{
	StopFollowing();
	Super::NativeDestruct();
}

void UInteractionListWidget::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (Rows && !RowWidgets.IsEmpty())
	{
		Rows->SetRenderTranslation(FVector2D(0.f, GetScrollOffset() * RowWidgets[0]->GetDesiredSize().Y));
	}
}

float UInteractionListWidget::GetScrollOffset() const
{
	return InteractionListScroll::Settle(ScrollStartOffset, static_cast<float>(FPlatformTime::Seconds() - ScrollStartTime), ScrollAnimTime);
}

void UInteractionListWidget::FollowOwningPlayer()
{
	APlayerController* Player = GetOwningPlayer();
	if (!Player || FollowedPlayer.Get() == Player)
	{
		return;
	}
	StopFollowing();
	FollowedPlayer = Player;
	Player->OnPossessedPawnChanged.AddUniqueDynamic(this, &UInteractionListWidget::HandlePossessedPawnChanged);
	if (ATypicalShooterPlayerController* ShooterPlayer = Cast<ATypicalShooterPlayerController>(Player))
	{
		ScreenOpenHandle = ShooterPlayer->GetScreenOpenChangedDelegate().AddWeakLambda(this, [this](bool) { HandleListChanged(); });
	}
	FollowInteraction(FindInteraction());
}

void UInteractionListWidget::StopFollowing()
{
	FollowInteraction(nullptr);
	if (APlayerController* Player = FollowedPlayer.Get())
	{
		Player->OnPossessedPawnChanged.RemoveDynamic(this, &UInteractionListWidget::HandlePossessedPawnChanged);
		if (ATypicalShooterPlayerController* ShooterPlayer = Cast<ATypicalShooterPlayerController>(Player))
		{
			ShooterPlayer->GetScreenOpenChangedDelegate().Remove(ScreenOpenHandle);
		}
	}
	FollowedPlayer.Reset();
	ScreenOpenHandle.Reset();
}

void UInteractionListWidget::HandlePossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	FollowInteraction(FindInteraction());
	HandleListChanged();
}

void UInteractionListWidget::FollowInteraction(UInteractionComponent* Interaction)
{
	if (FollowedInteraction.Get() == Interaction)
	{
		return;
	}
	if (UInteractionComponent* Old = FollowedInteraction.Get())
	{
		Old->GetCandidatesChangedDelegate().Remove(CandidatesHandle);
	}
	CandidatesHandle.Reset();
	FollowedInteraction = Interaction;
	if (Interaction)
	{
		CandidatesHandle = Interaction->GetCandidatesChangedDelegate().AddUObject(this, &UInteractionListWidget::HandleListChanged);
	}
}

void UInteractionListWidget::HandleListChanged()
{
	UpdateScroll();
	Refresh();
}

void UInteractionListWidget::UpdateScroll()
{
	// R6: after the selection moved, the rows start where they were and slide into place.
	const UInteractionComponent* Interaction = IsScreenOpen() ? nullptr : FollowedInteraction.Get();
	AActor* Selected = Interaction ? Interaction->GetSelectedCandidate() : nullptr;
	if (Selected == LastSelected.Get())
	{
		return;
	}
	const int32 Shift = InteractionListScroll::SelectionShift(Interaction, LastSelected.Get(), Selected);
	ScrollStartOffset = FMath::Clamp(GetScrollOffset() + Shift, -static_cast<float>(VisibleSlots), static_cast<float>(VisibleSlots));
	ScrollStartTime = FPlatformTime::Seconds();
	LastSelected = Selected;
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
	const UInteractionComponent* Interaction = FollowedInteraction.Get();
	const bool bShow = Interaction && !IsScreenOpen();
	const TArray<TWeakObjectPtr<AActor>> NoCandidates;
	const TArray<TWeakObjectPtr<AActor>>& Candidates = bShow ? Interaction->GetCandidates() : NoCandidates;
	const int32 SelectedIndex = bShow ? Interaction->GetSelectedIndex() : INDEX_NONE;
	bShowsTargets = !Candidates.IsEmpty();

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
			RowWidgets[Index]->ShowEntry(UInteractionComponent::GetCandidateLabel(Candidate, Interaction->GetOwner()),
				UInteractionComponent::GetCandidateColor(Candidate), RowSlot.bSelected, RowSlot.Opacity);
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

bool UInteractionListWidget::IsScreenOpen() const
{
	const ATypicalShooterPlayerController* Player = Cast<ATypicalShooterPlayerController>(GetOwningPlayer());
	return Player && Player->IsScreenOpen();
}
