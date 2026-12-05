// HUD list of interaction targets in reach (Docs/Features/Interaction.md, R5-R7): a drum of VisibleSlots rows laid out
// by InteractionListLayout, read every frame from the owning pawn's UInteractionComponent. Nothing is shown while the
// list is empty or the inventory screen is open. Base class of BP_InteractionHint.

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

	/** Current slide of the rows, in rows (positive = still shifted down); 0 when settled. */
	float GetScrollOffset() const { return ScrollOffset; }

	const TArray<TObjectPtr<UInteractionListRowWidget>>& GetRows() const { return RowWidgets; }

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** Panel the rows are added to, top to bottom (e.g. a vertical box). */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> Rows;

private:
	void CreateRows();
	void Refresh();
	UInteractionComponent* FindInteraction() const;
	bool IsInventoryOpened() const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInteractionListRowWidget>> RowWidgets;

	/** Scroll animation state (R6): rows slide from ScrollOffset rows towards 0. */
	float ScrollOffset = 0.f;
	TWeakObjectPtr<AActor> LastSelected;
};
