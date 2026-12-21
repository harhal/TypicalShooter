// Keys for flow tests, read from the input assets (Docs/Testing.md): a test presses the key the IMC_* assets map to an
// action, so editing a binding by hand never breaks a test. Direction keys of axis actions (WASD, arrows, D-pad, sticks)
// are the exception: one key alone does not say which way it moves, so tests name those keys.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Input/GameInputDefinitions.h"
#include "InputCoreTypes.h"

namespace InputTestKeys
{
	/** The action's first keyboard / mouse key in any context; logs an error (failing the test) if it has none. */
	inline FKey Keyboard(const TCHAR* Action)
	{
		const FKey Key = GameInput::FindKeyInAnyContext(Action, false);
		UE_CLOG(!Key.IsValid(), LogTemp, Error, TEXT("InputTestKeys: %s has no keyboard / mouse key in the IMC_* assets"), Action);
		return Key;
	}

	/** The action's first gamepad key in any context; logs an error (failing the test) if it has none. */
	inline FKey Gamepad(const TCHAR* Action)
	{
		const FKey Key = GameInput::FindKeyInAnyContext(Action, true);
		UE_CLOG(!Key.IsValid(), LogTemp, Error, TEXT("InputTestKeys: %s has no gamepad key in the IMC_* assets"), Action);
		return Key;
	}
}

#endif
