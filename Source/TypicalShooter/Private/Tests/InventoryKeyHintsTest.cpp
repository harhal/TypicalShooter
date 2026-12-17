// The key hints of the inventory screen (InventoryUI R-S12).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InventoryTestFixture.h"
#include "UI/InventoryKeyHints.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryKeyHintsTest, "TypicalShooter.Inventory.UI.KeyHints", InventoryCoreTest::Flags)
bool FInventoryKeyHintsTest::RunTest(const FString& Parameters)
{
	auto Keys = [](const EHardwareDevicePrimaryType Device, const bool bContainer)
	{
		return FString::JoinBy(InventoryKeyHints::Make(Device, bContainer, nullptr), TEXT(" "),
			[](const FInventoryKeyHint& Hint) { return Hint.Key.ToString(); });
	};
	using EDevice = EHardwareDevicePrimaryType;
	TestEqual(TEXT("Keyboard"), Keys(EDevice::KeyboardAndMouse, false), FString(TEXT("LMB Q Del RMB Tab")));
	TestEqual(TEXT("With a container: transfer and take all"), Keys(EDevice::KeyboardAndMouse, true), FString(TEXT("LMB E F Q Del RMB Tab")));
	TestEqual(TEXT("Gamepad"), Keys(EDevice::Gamepad, true), FString(TEXT("A X Y RT R3 B View")));
	TestEqual(TEXT("Unknown device: keyboard"), Keys(EDevice::Unspecified, false), Keys(EDevice::KeyboardAndMouse, false));
	for (const FInventoryKeyHint& Hint : InventoryKeyHints::Make(EDevice::Gamepad, true, nullptr))
	{
		TestFalse(TEXT("Every key says what it does"), Hint.Label.IsEmpty());
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
