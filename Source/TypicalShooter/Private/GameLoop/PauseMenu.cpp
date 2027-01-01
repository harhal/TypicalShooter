#include "GameLoop/PauseMenu.h"

#include "GameLoop/GameLoopSettings.h"
#include "PlayerOptions/PlayerOptions.h"

FPauseMenuState FPauseMenuState::Make(const bool bCanClockOut)
{
	FPauseMenuState State;
	State.Items = {EPauseMenuItem::Resume, EPauseMenuItem::KeyBindings, EPauseMenuItem::EnemyBars};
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
	case EPauseMenuItem::EnemyBars: return EPauseMenuAction::SwitchEnemyBars;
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
	return GetDefault<UGameLoopSettings>()->PauseMenuTitle;
}

FText PauseMenuTexts::Label(const EPauseMenuItem Item)
{
	const UGameLoopSettings& Settings = *GetDefault<UGameLoopSettings>();
	const FText& Name = Settings.PauseMenuItems.FindRef(Item);
	return Item == EPauseMenuItem::EnemyBars
		? FText::Format(Name, UPlayerOptions::Get().ShowsEnemyBars() ? Settings.SwitchOnText : Settings.SwitchOffText) : Name;
}

FText PauseMenuTexts::ItemsHints()
{
	return GetDefault<UGameLoopSettings>()->PauseMenuHints;
}

FText PauseMenuTexts::ConfirmTitle()
{
	return GetDefault<UGameLoopSettings>()->ClockOutTitle;
}

FText PauseMenuTexts::ConfirmWarning()
{
	return GetDefault<UGameLoopSettings>()->ClockOutWarning;
}

FText PauseMenuTexts::ConfirmHints()
{
	return GetDefault<UGameLoopSettings>()->ClockOutHints;
}
