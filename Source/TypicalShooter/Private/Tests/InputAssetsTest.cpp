// Tests for the game's input assets (InventoryUI R-I1): every action and context of GameInput's table exists as an asset
// (run -run=ApplyInputContent after changing the table), mappable actions carry their Player Mappable Keys settings, and
// the contexts map exactly the table's keys and modifiers.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Input/GameInputDefinitions.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "PlayerMappableKeySettings.h"

namespace InputAssetsTest
{
	EGameInputAxis GetAxis(const FEnhancedActionKeyMapping& Mapping)
	{
		bool bSwizzle = false;
		bool bNegate = false;
		for (const TObjectPtr<UInputModifier>& Modifier : Mapping.Modifiers)
		{
			bSwizzle |= Modifier && Modifier->IsA<UInputModifierSwizzleAxis>();
			bNegate |= Modifier && Modifier->IsA<UInputModifierNegate>();
		}
		return bSwizzle ? (bNegate ? EGameInputAxis::SwizzleNegate : EGameInputAxis::Swizzle) : (bNegate ? EGameInputAxis::Negate : EGameInputAxis::AsIs);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInputAssetsTest, "TypicalShooter.Input.Assets",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FInputAssetsTest::RunTest(const FString& Parameters)
{
	for (const FGameInputActionDef& Def : GameInput::GetActions())
	{
		const UInputAction* Action = LoadObject<UInputAction>(nullptr, *GameInput::GetActionPath(Def));
		if (TestNotNull(FString::Printf(TEXT("%s exists"), *Def.Name.ToString()), Action))
		{
			TestEqual(FString::Printf(TEXT("%s: value type"), *Def.Name.ToString()), Action->ValueType, Def.ValueType);
			// Generated actions carry their Player Mappable Keys settings (InventoryUI R-I2); template ones are left alone.
			const UPlayerMappableKeySettings* Settings = Action->GetPlayerMappableKeySettings();
			if (!Def.ExistingPath && Def.bPlayerMappable && TestNotNull(FString::Printf(TEXT("%s: mappable settings"), *Def.Name.ToString()), Settings))
			{
				TestEqual(FString::Printf(TEXT("%s: mapping name"), *Def.Name.ToString()), Settings->Name, GameInput::GetMappingName(Def));
				TestEqual(FString::Printf(TEXT("%s: display name"), *Def.Name.ToString()), Settings->DisplayName.ToString(), Def.DisplayName.ToString());
			}
			if (!Def.ExistingPath && !Def.bPlayerMappable)
			{
				TestNull(FString::Printf(TEXT("%s: not mappable"), *Def.Name.ToString()), Settings);
			}
		}
	}
	for (const FGameInputContextDef& Def : GameInput::GetContexts())
	{
		const UInputMappingContext* Context = GameInput::LoadContext(Def.Context);
		if (!TestNotNull(FString::Printf(TEXT("%s exists"), *Def.Name.ToString()), Context))
		{
			continue;
		}
		const TArray<FEnhancedActionKeyMapping>& Mappings = Context->GetMappings();
		if (!TestEqual(FString::Printf(TEXT("%s: mapping count"), *Def.Name.ToString()), Mappings.Num(), Def.Mappings.Num()))
		{
			continue;
		}
		for (int32 Index = 0; Index < Mappings.Num(); ++Index)
		{
			const FGameInputMappingDef& Expected = Def.Mappings[Index];
			const FString Where = FString::Printf(TEXT("%s #%d (%s)"), *Def.Name.ToString(), Index, *Expected.Key.ToString());
			TestEqual(Where + TEXT(": action"), GetNameSafe(Mappings[Index].Action), Expected.Action.ToString());
			TestEqual(Where + TEXT(": key"), Mappings[Index].Key, Expected.Key);
			TestTrue(Where + TEXT(": modifiers"), InputAssetsTest::GetAxis(Mappings[Index]) == Expected.Axis);
		}
	}
	return true;
}

#endif
