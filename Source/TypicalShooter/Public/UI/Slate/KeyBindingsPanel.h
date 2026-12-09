// Key bindings screen (InventoryUI R-I2, I3): a framed list of the mappable actions by group, each with its keyboard /
// mouse key on a button. Clicking a row listens for the next key or mouse button (Escape cancels, gamepad keys are
// ignored); Reset restores the defaults. The data and actions come from outside (GameInputBindings in the game).

#pragma once

#include "CoreMinimal.h"
#include "Input/GameInputBindings.h"
#include "Widgets/SCompoundWidget.h"

class SVerticalBox;
class STextBlock;

class TYPICALSHOOTER_API SKeyBindingsPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SKeyBindingsPanel) {}
		SLATE_ARGUMENT(TFunction<TArray<FGameInputBinding>()>, GetBindings)
		/** Binds the action's keyboard key; false if refused. */
		SLATE_ARGUMENT(TFunction<bool(FName, const FKey&)>, OnRebind)
		SLATE_ARGUMENT(TFunction<void()>, OnReset)
		SLATE_ARGUMENT(TFunction<void()>, OnClose)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Re-reads the bindings and rebuilds the rows. */
	void Refresh();
	/** The row's button was clicked: the next key goes to this action. */
	void StartListening(FName Action);
	void StopListening();
	FName GetListeningAction() const { return ListeningAction; }
	/** Restores the defaults (the Reset button). */
	void Reset();

	int32 GetRowCount() const { return KeyTexts.Num(); }
	/** Text on the action's key button. */
	FText GetKeyText(FName Action) const;
	static FText GetListeningText();

	virtual bool SupportsKeyboardFocus() const override { return true; }
	/** Preview (tunnel) events: while listening the panel takes the key before a focused / hovered button does. */
	virtual FReply OnPreviewKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnPreviewMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;

private:
	TSharedRef<SWidget> MakeRow(const FGameInputBinding& Binding);
	TSharedRef<SWidget> MakeButton(const FText& Label, TFunction<void()> OnClicked) const;
	/** Binds Key to the listening action; true if the event was taken. */
	bool Capture(const FKey& Key);
	void UpdateKeyTexts();

	TFunction<TArray<FGameInputBinding>()> GetBindings;
	TFunction<bool(FName, const FKey&)> OnRebind;
	TFunction<void()> OnReset;
	TFunction<void()> OnClose;

	TArray<FGameInputBinding> Bindings;
	TMap<FName, TSharedPtr<STextBlock>> KeyTexts;
	TSharedPtr<SVerticalBox> Rows;
	FName ListeningAction;
	FSlateBrush Frame;
};
