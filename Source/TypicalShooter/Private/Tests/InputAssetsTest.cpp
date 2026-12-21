// Rules of the game's input assets (InventoryUI R-I1, R-I2; RemoveGenerators R4), edited by hand in the editor: every
// action the code binds exists, the contexts map only the game's actions, every rebindable action has a unique Player
// Mappable Keys name, a display name, a group and a keyboard / mouse key, and the inventory works on a gamepad.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Input/GameInputDefinitions.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "PlayerMappableKeySettings.h"

namespace InputAssetsTest
{
	/** The actions the controller and the attack input bind by name. */
	const TCHAR* const BoundActions[] = {TEXT("IA_InteractionSelect"), TEXT("IA_KeyBindings"), TEXT("IA_PauseMenu"),
		TEXT("IA_PrimaryAttack"), TEXT("IA_Grenade"), TEXT("IA_Shield"), TEXT("IA_Sprint"), TEXT("IA_SprintToggle"), TEXT("IA_Reload"),
		TEXT("IA_InventoryNavigate"), TEXT("IA_InventoryConfirm"), TEXT("IA_InventoryCancel"), TEXT("IA_InventorySwitchGrid"),
		TEXT("IA_InventoryTake"), TEXT("IA_InventoryTakeAll"), TEXT("IA_InventoryRotate"), TEXT("IA_InventoryDestroy"),
		TEXT("IA_DialogNavigate"), TEXT("IA_DialogConfirm"), TEXT("IA_DialogCancel")};

	/** Inventory commands a gamepad must reach. */
	const TCHAR* const GamepadInventoryActions[] = {TEXT("IA_InventoryConfirm"), TEXT("IA_InventoryCancel"),
		TEXT("IA_InventorySwitchGrid"), TEXT("IA_InventoryTake"), TEXT("IA_InventoryTakeAll"), TEXT("IA_InventoryRotate"),
		TEXT("IA_InventoryDestroy")};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInputAssetsTest, "TypicalShooter.Input.Assets",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FInputAssetsTest::RunTest(const FString& Parameters)
{
	using namespace InputAssetsTest;
	for (const TCHAR* Name : BoundActions)
	{
		TestNotNull(FString::Printf(TEXT("%s exists"), Name), GameInput::LoadAction(Name));
	}
	for (const EGameInputContext Context : GameInput::GetContexts())
	{
		const FString ContextName = GameInput::GetContextName(Context).ToString();
		const UInputMappingContext* Asset = GameInput::LoadContext(Context);
		if (!TestNotNull(ContextName + TEXT(" exists"), Asset))
		{
			continue;
		}
		for (const FEnhancedActionKeyMapping& Mapping : Asset->GetMappings())
		{
			const FString Where = ContextName + TEXT(" ") + Mapping.Key.ToString();
			if (TestNotNull(Where + TEXT(": has an action"), Mapping.Action.Get()))
			{
				TestTrue(Where + TEXT(": the action lives in the game's actions folder"),
					Mapping.Action->GetPathName().StartsWith(GameInput::GetActionsFolder() + TEXT("/")));
			}
		}
	}
	TSet<FName> MappingNames;
	for (const UInputAction* Action : GameInput::GetMappableActions())
	{
		const FString Name = Action->GetName();
		const UPlayerMappableKeySettings* Settings = Action->GetPlayerMappableKeySettings();
		bool bDuplicate = false;
		MappingNames.Add(Settings->Name, &bDuplicate);
		TestFalse(Name + TEXT(": has a unique mapping name"), Settings->Name.IsNone() || bDuplicate);
		TestFalse(Name + TEXT(": has a display name"), Settings->DisplayName.IsEmpty());
		TestFalse(Name + TEXT(": has a group"), Settings->DisplayCategory.IsEmpty());
		TestTrue(Name + TEXT(": has a keyboard / mouse key"), GameInput::GetDefaultKeyboardKey(Action->GetFName()).IsValid());
	}
	TestTrue(TEXT("Some actions are rebindable"), MappingNames.Num() > 0);
	for (const TCHAR* Name : GamepadInventoryActions)
	{
		TestTrue(FString::Printf(TEXT("%s has a gamepad key"), Name), GameInput::FindGamepadKey(EGameInputContext::Inventory, Name).IsValid());
	}
	return true;
}

#endif
