// The pause menu's panel (GameLoop R17): the items page (title, a row per item, the selected one highlighted and
// marked, hints) or the clock out confirmation (question, loot warning, hints). Rows answer the mouse: hover selects,
// click activates. Font and colours from the HUD style.

#pragma once

#include "CoreMinimal.h"
#include "GameLoop/PauseMenu.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "UI/Style/HudStyleSettings.h"
#include "Widgets/SCompoundWidget.h"

class SBorder;

DECLARE_DELEGATE_OneParam(FOnPauseMenuItem, EPauseMenuItem);

class TYPICALSHOOTER_API SPauseMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPauseMenu) {}
		SLATE_EVENT(FOnPauseMenuItem, OnHovered)
		SLATE_EVENT(FOnPauseMenuItem, OnClicked)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Rebuilds the panel for State. */
	void SetState(const FPauseMenuState& State);

	/** The texts shown now, top to bottom (tests). */
	const TArray<FText>& GetShownTexts() const { return ShownTexts; }

private:
	TSharedRef<SWidget> MakeItems(const FPauseMenuState& State);
	TSharedRef<SWidget> MakeConfirm();
	TSharedRef<SWidget> MakeText(const FText& Text, EHudFont Font, EHudColor Color);

	FOnPauseMenuItem OnHovered;
	FOnPauseMenuItem OnClicked;
	TSharedPtr<SBorder> Panel;
	TArray<FText> ShownTexts;
	FSlateBrush ItemsFrame;
	FSlateBrush DangerFrame;
	FButtonStyle RowStyle;
};
