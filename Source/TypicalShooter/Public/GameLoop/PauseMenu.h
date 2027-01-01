// The pause menu's pure state (GameLoop R16, R17): its items, the selection and the clock out confirmation page. The
// game does not stop (a run may be networked): the menu only takes the player's input. UPauseMenuComponent shows it.

#pragma once

#include "CoreMinimal.h"
#include "PauseMenu.generated.h"

UENUM()
enum class EPauseMenuItem : uint8
{
	Resume,
	KeyBindings,
	/** Switches the bars over the enemies on and off (push and stun R20d). */
	EnemyBars,
	/** Leave the shift; only while the own pawn is alive in a run. */
	ClockOut,
	Quit,
};

enum class EPauseMenuPage : uint8
{
	Items,
	/** "CLOCK OUT? ALL LOOT FOUND WILL BE LOST". */
	ConfirmClockOut,
};

/** What a confirm / cancel asks the menu's owner to do. */
enum class EPauseMenuAction : uint8
{
	None,
	Close,
	OpenKeyBindings,
	SwitchEnemyBars,
	ClockOut,
	Quit,
};

struct TYPICALSHOOTER_API FPauseMenuState
{
	TArray<EPauseMenuItem> Items;
	int32 Selected = 0;
	EPauseMenuPage Page = EPauseMenuPage::Items;

	/** Resume, Key bindings, Enemy bars, Clock out (when allowed), Quit; Resume selected. */
	static FPauseMenuState Make(bool bCanClockOut);

	EPauseMenuItem GetSelectedItem() const;
	/** Moves the selection (+1 = down), clamped at the ends; only on the items page. */
	void Step(int32 Direction);
	/** Selects the item (mouse hover); ignored when absent or on the confirmation page. */
	void Select(EPauseMenuItem Item);
	/** A / Enter / click: the selected item's action; Clock out first opens the confirmation page. */
	EPauseMenuAction Confirm();
	/** B / right mouse: the confirmation page goes back to the items, the items close the menu. */
	EPauseMenuAction Cancel();
};

namespace PauseMenuTexts
{
	TYPICALSHOOTER_API FText Title();
	/** Of a switch: with its state now. */
	TYPICALSHOOTER_API FText Label(EPauseMenuItem Item);
	TYPICALSHOOTER_API FText ItemsHints();
	TYPICALSHOOTER_API FText ConfirmTitle();
	/** "ALL LOOT FOUND WILL BE LOST". */
	TYPICALSHOOTER_API FText ConfirmWarning();
	TYPICALSHOOTER_API FText ConfirmHints();
}
