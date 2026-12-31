// The key bindings screen (InventoryUI R-I2, I3) without a window: a fake list of bindings, rows show the keys, a row
// listens for the next keyboard key / mouse button, Escape cancels, gamepad keys are ignored, Reset resets.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Input/GameInputBindings.h"
#include "Input/Events.h"
#include "UI/Slate/KeyBindingsPanel.h"

namespace InputRebindScreenTest
{
	struct FFakeBindings
	{
		TArray<FGameInputBinding> Bindings;
		TArray<TPair<FName, FKey>> Rebinds;
		int32 Resets = 0;

		FFakeBindings()
		{
			Bindings.Add({TEXT("IA_CoolWeapon"), TEXT("CoolWeapon"), FText::FromString(TEXT("CoolWeapon")), FText::FromString(TEXT("Combat")), EKeys::R, EKeys::R});
			Bindings.Add({TEXT("IA_InventoryTake"), TEXT("InventoryTake"), FText::FromString(TEXT("Take")), FText::FromString(TEXT("Inventory")), EKeys::R, EKeys::R});
		}

		TSharedRef<SKeyBindingsPanel> MakePanel()
		{
			return SNew(SKeyBindingsPanel)
				.GetBindings([this] { return Bindings; })
				.OnRebind([this](const FName Action, const FKey& Key)
				{
					Rebinds.Add({Action, Key});
					Bindings.FindByPredicate([Action](const FGameInputBinding& Each) { return Each.Action == Action; })->Key = Key;
					return true;
				})
				.OnReset([this]
				{
					++Resets;
					for (FGameInputBinding& Binding : Bindings)
					{
						Binding.Key = Binding.DefaultKey;
					}
				});
		}
	};

	FReply PressKey(SKeyBindingsPanel& Panel, const FKey& Key)
	{
		return Panel.OnPreviewKeyDown(FGeometry(), FKeyEvent(Key, FModifierKeysState(), 0, false, 0, 0));
	}

	FReply PressMouse(SKeyBindingsPanel& Panel, const FKey& Button)
	{
		return Panel.OnPreviewMouseButtonDown(FGeometry(), FPointerEvent(0, FVector2f::ZeroVector, FVector2f::ZeroVector, {Button}, Button, 0.f, FModifierKeysState()));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInputRebindScreenTest, "TypicalShooter.Input.RebindScreen",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FInputRebindScreenTest::RunTest(const FString& Parameters)
{
	using namespace InputRebindScreenTest;
	FFakeBindings Fake;
	const TSharedRef<SKeyBindingsPanel> Panel = Fake.MakePanel();
	const FName Cooling = TEXT("IA_CoolWeapon");

	TestEqual(TEXT("one row per binding"), Panel->GetRowCount(), 2);
	TestEqual(TEXT("row shows the key"), Panel->GetKeyText(Cooling).ToString(), EKeys::R.GetDisplayName().ToString());
	TestFalse(TEXT("keys pass through while not listening"), PressKey(*Panel, EKeys::F1).IsEventHandled());

	Panel->StartListening(Cooling);
	TestEqual(TEXT("listening row"), Panel->GetListeningAction(), Cooling);
	TestEqual(TEXT("listening row asks for a key"), Panel->GetKeyText(Cooling).ToString(), SKeyBindingsPanel::GetListeningText().ToString());
	TestTrue(TEXT("a gamepad key is swallowed"), PressKey(*Panel, EKeys::Gamepad_FaceButton_Bottom).IsEventHandled());
	TestEqual(TEXT("a gamepad key is not bound"), Fake.Rebinds.Num(), 0);
	TestEqual(TEXT("still listening after a gamepad key"), Panel->GetListeningAction(), Cooling);
	TestTrue(TEXT("Escape is handled"), PressKey(*Panel, EKeys::Escape).IsEventHandled());
	TestEqual(TEXT("Escape cancels"), Panel->GetListeningAction(), FName());
	TestEqual(TEXT("Escape binds nothing"), Fake.Rebinds.Num(), 0);
	TestEqual(TEXT("cancelled row shows the old key"), Panel->GetKeyText(Cooling).ToString(), EKeys::R.GetDisplayName().ToString());

	Panel->StartListening(Cooling);
	TestTrue(TEXT("T is handled"), PressKey(*Panel, EKeys::T).IsEventHandled());
	if (TestEqual(TEXT("one rebind"), Fake.Rebinds.Num(), 1))
	{
		TestEqual(TEXT("rebind action"), Fake.Rebinds[0].Key, Cooling);
		TestEqual(TEXT("rebind key"), Fake.Rebinds[0].Value, EKeys::T);
	}
	TestEqual(TEXT("listening stops"), Panel->GetListeningAction(), FName());
	TestEqual(TEXT("row shows the new key"), Panel->GetKeyText(Cooling).ToString(), EKeys::T.GetDisplayName().ToString());

	Panel->StartListening(TEXT("IA_InventoryTake"));
	TestTrue(TEXT("a mouse button is handled"), PressMouse(*Panel, EKeys::ThumbMouseButton).IsEventHandled());
	TestEqual(TEXT("mouse button bound"), Panel->GetKeyText(TEXT("IA_InventoryTake")).ToString(), EKeys::ThumbMouseButton.GetDisplayName().ToString());

	Panel->Reset();
	TestEqual(TEXT("reset called"), Fake.Resets, 1);
	TestEqual(TEXT("reset row shows the default"), Panel->GetKeyText(Cooling).ToString(), EKeys::R.GetDisplayName().ToString());
	return true;
}

#endif
