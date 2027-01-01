// Tests for the pause menu's pure state (GameLoop R17): items with / without Clock out, selection, confirm / cancel.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameLoop/PauseMenu.h"

namespace GameLoopPauseMenuTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopPauseMenuItemsTest, "TypicalShooter.GameLoop.PauseMenu.Items", GameLoopPauseMenuTest::Flags)
bool FGameLoopPauseMenuItemsTest::RunTest(const FString& Parameters)
{
	const FPauseMenuState Run = FPauseMenuState::Make(true);
	TestTrue(TEXT("In a run: resume, key bindings, enemy bars, clock out, quit"), Run.Items == TArray<EPauseMenuItem>{
		EPauseMenuItem::Resume, EPauseMenuItem::KeyBindings, EPauseMenuItem::EnemyBars, EPauseMenuItem::ClockOut, EPauseMenuItem::Quit});
	TestTrue(TEXT("Resume is selected first"), Run.GetSelectedItem() == EPauseMenuItem::Resume);
	TestTrue(TEXT("The items page first"), Run.Page == EPauseMenuPage::Items);
	const FPauseMenuState Lobby = FPauseMenuState::Make(false);
	TestTrue(TEXT("Not in a run: no clock out"), Lobby.Items == TArray<EPauseMenuItem>{
		EPauseMenuItem::Resume, EPauseMenuItem::KeyBindings, EPauseMenuItem::EnemyBars, EPauseMenuItem::Quit});
	TestEqual(TEXT("Clock out label"), PauseMenuTexts::Label(EPauseMenuItem::ClockOut).ToString(), FString(TEXT("CLOCK OUT")));
	TestEqual(TEXT("The confirmation"), PauseMenuTexts::ConfirmTitle().ToString(), FString(TEXT("CLOCK OUT?")));
	TestEqual(TEXT("The warning"), PauseMenuTexts::ConfirmWarning().ToString(), FString(TEXT("ALL LOOT FOUND WILL BE LOST")));
	for (const EPauseMenuItem Item : Run.Items)
	{
		TestFalse(TEXT("Every item has a label"), PauseMenuTexts::Label(Item).IsEmpty());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopPauseMenuSelectionTest, "TypicalShooter.GameLoop.PauseMenu.Selection", GameLoopPauseMenuTest::Flags)
bool FGameLoopPauseMenuSelectionTest::RunTest(const FString& Parameters)
{
	FPauseMenuState State = FPauseMenuState::Make(true);
	State.Step(-1);
	TestTrue(TEXT("Up at the top stays"), State.GetSelectedItem() == EPauseMenuItem::Resume);
	State.Step(1);
	TestTrue(TEXT("Down: key bindings"), State.GetSelectedItem() == EPauseMenuItem::KeyBindings);
	for (int32 Press = 0; Press <= State.Items.Num(); ++Press)
	{
		State.Step(1);
	}
	TestTrue(TEXT("Down at the bottom stays"), State.GetSelectedItem() == EPauseMenuItem::Quit);
	State.Select(EPauseMenuItem::ClockOut);
	TestTrue(TEXT("Hover selects"), State.GetSelectedItem() == EPauseMenuItem::ClockOut);
	FPauseMenuState Lobby = FPauseMenuState::Make(false);
	Lobby.Select(EPauseMenuItem::ClockOut);
	TestTrue(TEXT("An absent item is not selected"), Lobby.GetSelectedItem() == EPauseMenuItem::Resume);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopPauseMenuActionsTest, "TypicalShooter.GameLoop.PauseMenu.Actions", GameLoopPauseMenuTest::Flags)
bool FGameLoopPauseMenuActionsTest::RunTest(const FString& Parameters)
{
	FPauseMenuState State = FPauseMenuState::Make(true);
	TestTrue(TEXT("Resume closes"), State.Confirm() == EPauseMenuAction::Close);
	State.Select(EPauseMenuItem::KeyBindings);
	TestTrue(TEXT("Key bindings"), State.Confirm() == EPauseMenuAction::OpenKeyBindings);
	State.Select(EPauseMenuItem::EnemyBars);
	TestTrue(TEXT("Enemy bars: a switch"), State.Confirm() == EPauseMenuAction::SwitchEnemyBars);
	State.Select(EPauseMenuItem::Quit);
	TestTrue(TEXT("Quit"), State.Confirm() == EPauseMenuAction::Quit);

	State.Select(EPauseMenuItem::ClockOut);
	TestTrue(TEXT("Clock out asks first"), State.Confirm() == EPauseMenuAction::None);
	TestTrue(TEXT("The confirmation page"), State.Page == EPauseMenuPage::ConfirmClockOut);
	State.Step(-1);
	State.Select(EPauseMenuItem::Resume);
	TestTrue(TEXT("The confirmation keeps its item"), State.GetSelectedItem() == EPauseMenuItem::ClockOut);
	TestTrue(TEXT("Back to the items"), State.Cancel() == EPauseMenuAction::None);
	TestTrue(TEXT("The items page again"), State.Page == EPauseMenuPage::Items);
	TestTrue(TEXT("Cancel on the items closes"), State.Cancel() == EPauseMenuAction::Close);

	State.Confirm();
	TestTrue(TEXT("Confirmed: clock out"), State.Confirm() == EPauseMenuAction::ClockOut);
	return true;
}

#endif
