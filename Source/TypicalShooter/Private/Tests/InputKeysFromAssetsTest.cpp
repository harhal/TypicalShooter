// The game reads its keys from the input assets (RemoveGenerators R4): a key changed in IMC_* (by hand in the editor) is the
// default key of the rebind screen and of the inventory key hints, with no table in code to follow.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Input/GameInputDefinitions.h"
#include "InputAction.h"
#include "InputMappingContext.h"

namespace InputKeysFromAssetsTest
{
	/** Swaps the key of the first mapping of Action in Context whose key passes Filter for the scope. */
	struct FScopedKeySwap
	{
		FEnhancedActionKeyMapping* Mapping = nullptr;
		FKey Original;

		FScopedKeySwap(UInputMappingContext& Context, const FName Action, const FKey& NewKey, TFunctionRef<bool(const FKey&)> Filter)
		{
			for (FEnhancedActionKeyMapping& Each : const_cast<TArray<FEnhancedActionKeyMapping>&>(Context.GetMappings()))
			{
				if (Each.Action && Each.Action->GetFName() == Action && Filter(Each.Key))
				{
					Mapping = &Each;
					Original = Each.Key;
					Each.Key = NewKey;
					return;
				}
			}
		}

		~FScopedKeySwap()
		{
			if (Mapping)
			{
				Mapping->Key = Original;
			}
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInputKeysFromAssetsTest, "TypicalShooter.Input.KeysFromAssets",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FInputKeysFromAssetsTest::RunTest(const FString& Parameters)
{
	using namespace InputKeysFromAssetsTest;
	UInputMappingContext* Attack = GameInput::LoadContext(EGameInputContext::Attack);
	UInputMappingContext* Inventory = GameInput::LoadContext(EGameInputContext::Inventory);
	if (!TestNotNull(TEXT("IMC_Attack"), Attack) || !TestNotNull(TEXT("IMC_Inventory"), Inventory))
	{
		return false;
	}
	{
		const FScopedKeySwap Swap(*Attack, TEXT("IA_CoolWeapon"), EKeys::T, [](const FKey& Key) { return !Key.IsGamepadKey(); });
		TestNotNull(TEXT("IMC_Attack maps IA_CoolWeapon to a keyboard key"), Swap.Mapping);
		TestEqual(TEXT("The cooling's default keyboard key follows the asset"), GameInput::GetDefaultKeyboardKey(TEXT("IA_CoolWeapon")), EKeys::T);
	}
	{
		const FScopedKeySwap Swap(*Inventory, TEXT("IA_InventoryRotate"), EKeys::Gamepad_LeftTrigger, [](const FKey& Key) { return Key.IsGamepadKey(); });
		TestNotNull(TEXT("IMC_Inventory maps IA_InventoryRotate to a gamepad key"), Swap.Mapping);
		TestEqual(TEXT("The rotate hint's gamepad key follows the asset"),
			GameInput::FindGamepadKey(EGameInputContext::Inventory, TEXT("IA_InventoryRotate")), EKeys::Gamepad_LeftTrigger);
	}
	return true;
}

#endif
