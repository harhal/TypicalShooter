#include "GameLoop/PauseMenu.h"

#define LOCTEXT_NAMESPACE "PauseMenu"

FPauseMenuState FPauseMenuState::Make(const bool bCanClockOut)
{
	FPauseMenuState State;
	State.Items = {EPauseMenuItem::Resume, EPauseMenuItem::KeyBindings};
	if (bCanClockOut)
	{
		State.Items.Add(EPauseMenuItem::ClockOut);
	}
	State.Items.Add(EPauseMenuItem::Quit);
	return State;
}

EPauseMenuItem FPauseMenuState::GetSelectedItem() const
{
	return Items.IsValidIndex(Selected) ? Items[Selected] : EPauseMenuItem::Resume;
}

void FPauseMenuState::Step(const int32 Direction)
{
	if (Page == EPauseMenuPage::Items && Items.Num() > 0)
	{
		Selected = FMath::Clamp(Selected + FMath::Sign(Direction), 0, Items.Num() - 1);
	}
}

void FPauseMenuState::Select(const EPauseMenuItem Item)
{
	if (const int32 Index = Items.IndexOfByKey(Item); Page == EPauseMenuPage::Items && Index != INDEX_NONE)
	{
		Selected = Index;
	}
}

EPauseMenuAction FPauseMenuState::Confirm()
{
	if (Page == EPauseMenuPage::ConfirmClockOut)
	{
		return EPauseMenuAction::ClockOut;
	}
	switch (GetSelectedItem())
	{
	case EPauseMenuItem::Resume: return EPauseMenuAction::Close;
	case EPauseMenuItem::KeyBindings: return EPauseMenuAction::OpenKeyBindings;
	case EPauseMenuItem::ClockOut:
		Page = EPauseMenuPage::ConfirmClockOut;
		return EPauseMenuAction::None;
	case EPauseMenuItem::Quit: return EPauseMenuAction::Quit;
	}
	return EPauseMenuAction::None;
}

EPauseMenuAction FPauseMenuState::Cancel()
{
	if (Page == EPauseMenuPage::ConfirmClockOut)
	{
		Page = EPauseMenuPage::Items;
		return EPauseMenuAction::None;
	}
	return EPauseMenuAction::Close;
}

FText PauseMenuTexts::Title()
{
	return LOCTEXT("Title", "MENU");
}

FText PauseMenuTexts::Label(const EPauseMenuItem Item)
{
	switch (Item)
	{
	case EPauseMenuItem::Resume: return LOCTEXT("Resume", "RESUME");
	case EPauseMenuItem::KeyBindings: return LOCTEXT("KeyBindings", "KEY BINDINGS");
	case EPauseMenuItem::ClockOut: return LOCTEXT("ClockOut", "CLOCK OUT");
	case EPauseMenuItem::Quit: return LOCTEXT("Quit", "QUIT");
	}
	return FText::GetEmpty();
}

FText PauseMenuTexts::ItemsHints()
{
	return LOCTEXT("ItemsHints", "Up / Down - choose      A / Enter - select      B / Right mouse - back");
}

FText PauseMenuTexts::ConfirmTitle()
{
	return LOCTEXT("ConfirmTitle", "CLOCK OUT?");
}

FText PauseMenuTexts::ConfirmWarning()
{
	return LOCTEXT("ConfirmWarning", "ALL LOOT FOUND WILL BE LOST");
}

FText PauseMenuTexts::ConfirmHints()
{
	return LOCTEXT("ConfirmHints", "A / Enter - clock out      B / Right mouse - stay");
}

#undef LOCTEXT_NAMESPACE
