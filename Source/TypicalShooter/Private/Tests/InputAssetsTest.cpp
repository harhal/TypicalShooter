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
	for (int32 Index = 0; Index < static_cast<int32>(EGameInputAction::Count); ++Index)
	{
		const EGameInputAction Action = static_cast<EGameInputAction>(Index);
		TestNotNull(UEnum::GetValueAsString(Action) + TEXT(" has an asset"), GameInput::LoadAction(Action));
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
				TestTrue(Where + TEXT(": it is one of the game's actions"), GameInput::LoadAction(Mapping.Action->GetFName()) == Mapping.Action);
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
