// Tests for InteractionKeyHint::Label: the interact key shown on the selected list row follows the last used device.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Interaction/InteractionKeyHint.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInteractionKeyHintTest, "TypicalShooter.Interaction.KeyHint",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FInteractionKeyHintTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Keyboard and mouse: E"), InteractionKeyHint::Label(EHardwareDevicePrimaryType::KeyboardAndMouse).ToString(), FString(TEXT("E")));
	TestEqual(TEXT("Gamepad: X"), InteractionKeyHint::Label(EHardwareDevicePrimaryType::Gamepad).ToString(), FString(TEXT("X")));
	TestEqual(TEXT("Unknown device: E"), InteractionKeyHint::Label(EHardwareDevicePrimaryType::Unspecified).ToString(), FString(TEXT("E")));
	TestEqual(TEXT("No player: unknown device"), InteractionKeyHint::LastUsedDevice(nullptr), EHardwareDevicePrimaryType::Unspecified);
	return true;
}

#endif
