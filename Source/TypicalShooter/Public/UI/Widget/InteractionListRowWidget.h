// One row of the interaction target list (Docs/Features/Interaction.md, R5): the target's name and, on the selected row,
// the interact key hint. Base class of BP_InteractionItem (lay the row out there).

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InteractionListRowWidget.generated.h"

class UTextBlock;

UCLASS(Abstract)
class TYPICALSHOOTER_API UInteractionListRowWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Shows the row with Name; the key hint only on the selected row. Color = of the target itself (a rarity), else by the selection. */
	void ShowEntry(const FText& Name, const TOptional<FLinearColor>& Color, bool bSelected, float Opacity);

	/** Hides the row but keeps its space, so the other rows do not move. */
	void ShowEmpty();

	bool IsEntryShown() const;
	FText GetShownName() const;
	FLinearColor GetShownColor() const;
	bool IsKeyHintShown() const;

protected:
	/** Name of the text block inside the key hint that shows the key. */
	UPROPERTY(EditDefaultsOnly, Category = "Interaction List")
	FName KeyTextName;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> NameText;

	/** Interact key hint (BP_KeyHint), shown on the selected row only. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> KeyHint;
};
