// HUD list of interaction targets in reach (Docs/Features/Interaction.md, R5-R7): a drum of VisibleSlots rows laid out
// by InteractionListLayout. Event driven, like the combat HUD: it follows the owning player's pawn and refreshes when its
// UInteractionComponent reports new candidates / selection or a screen opens or closes - nothing is polled per frame, so
// it works whether or not the HUD is painted. Nothing is shown while the list is empty or a screen (inventory, lobby
// station, pause menu) is open. Base class of BP_InteractionHint.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InteractionListWidget.generated.h"

class UInteractionComponent;
class UInteractionListRowWidget;
class UPanelWidget;

UCLASS(Abstract)
class TYPICALSHOOTER_API UInteractionListWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Row widget (BP_InteractionItem), created VisibleSlots times into Rows. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction List")
	TSubclassOf<UInteractionListRowWidget> RowClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction List", meta = (ClampMin = 1))
	int32 VisibleSlots = 5;

	/** Row of the selected target, counted from the top. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction List", meta = (ClampMin = 0))
	int32 SelectedSlot = 2;

	/** Opacity of a target in the top / bottom row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction List", meta = (ClampMin = 0, ClampMax = 1))
	float EdgeSlotOpacity = 0.4f;

	/** Seconds the rows take to slide into place after the selection moved; 0 = instant (R6). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction List", meta = (ClampMin = 0))
	float ScrollAnimTime = 0.12f;

	/** Draw a pixel frame round the list while it shows targets (HudStyle U3); painted over it, layout untouched. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction List")
	bool bDrawFrame = true;

	/** Gap between the rows and the frame, px. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction List", meta = (ClampMin = 0))
	float FramePadding = 6.f;

	/** The HUD frame, edges only: it is painted over the rows and must not hide them. */
	static FSlateBrush MakeFrameBrush();

	/** Current slide of the rows, in rows (positive = still shifted down); 0 when settled. A function of time since the
	 *  selection moved, not of painted frames. */
	float GetScrollOffset() const;

	const TArray<TObjectPtr<UInteractionListRowWidget>>& GetRows() const { return RowWidgets; }

	/** Some target is listed now. */
	bool ShowsTargets() const { return bShowsTargets; }

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	/** Visual only: moves the rows by GetScrollOffset. */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	/** Panel the rows are added to, top to bottom (e.g. a vertical box). */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> Rows;

private:
	void CreateRows();
	/** Starts following the owning player: its pawn's interaction component and its screens. */
	void FollowOwningPlayer();
	void StopFollowing();
	UFUNCTION()
	void HandlePossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);
	void FollowInteraction(UInteractionComponent* Interaction);
	/** Candidates, selection or a screen changed: slide by the selection's move, fill the rows. */
	void HandleListChanged();
	void UpdateScroll();
	void Refresh();
	UInteractionComponent* FindInteraction() const;
	/** A screen (inventory, lobby station, pause menu) covers the game: no targets listed. */
	bool IsScreenOpen() const;
	/** Where the frame goes, in this widget's space: round the rows at rest, as wide as the widest row. */
	FSlateRect GetFrameRect() const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInteractionListRowWidget>> RowWidgets;

	/** Scroll animation (R6): rows slide from ScrollStartOffset rows (at ScrollStartTime, platform seconds) towards 0. */
	float ScrollStartOffset = 0.f;
	double ScrollStartTime = 0.0;
	TWeakObjectPtr<APlayerController> FollowedPlayer;
	TWeakObjectPtr<UInteractionComponent> FollowedInteraction;
	FDelegateHandle CandidatesHandle;
	FDelegateHandle ScreenOpenHandle;
	/** Some target is listed (set by Refresh): the frame is drawn only then. */
	bool bShowsTargets = false;
	FSlateBrush FrameBrush;
	TWeakObjectPtr<AActor> LastSelected;
};
