// Content of the power sources (power sources R16, R17): the starting loadout runs on a pain converter (no endless
// source left) and its weapons have magazines; the converters, batteries and souls made for the level and loot get
// their refill kinds and pixel icons.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InventoryItemManifest.h"
#include "ItemFragment.h"
#include "PowerGrid/DefaultLoadout.h"
#include "PowerGrid/PowerGridFragment.h"
#include "PowerGrid/PowerResourceFragment.h"
#include "PowerGrid/PowerSourceItems.h"
#include "UI/Style/ItemIcons.h"

namespace PowerSourcesContentTest
{
	const FPowerGrid_ItemFragment* PowerOf(const FInventoryItemManifest& Manifest)
	{
		return Manifest.GetFragmentOfType<FPowerGrid_ItemFragment>();
	}

	FString NameOf(const FInventoryItemManifest& Manifest)
	{
		const FInfo_ItemFragment* Info = Manifest.GetFragmentOfType<FInfo_ItemFragment>();
		return Info ? Info->DisplayName.ToString() : FString();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesContentLoadoutTest, "TypicalShooter.PowerSources.Content.StartingLoadout",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPowerSourcesContentLoadoutTest::RunTest(const FString& Parameters)
{
	using namespace PowerSourcesContentTest;
	int32 Sources = 0;
	for (const FStartingInventoryItem& Item : DefaultLoadout::MakeStartingItems())
	{
		const FPowerGrid_ItemFragment* Power = PowerOf(Item.Manifest);
		if (Power && Power->ItemType == EPowerItemType::Source)
		{
			++Sources;
			TestTrue(TEXT("No endless source in the starting loadout (R16)"), Power->Source.UsesCharge());
			TestEqual(TEXT("It is a pain converter"), Power->Source.Refill, EPowerSourceRefill::Pain);
		}
		if (Power && Power->ItemType == EPowerItemType::Receiver && Power->Receiver.Type == EReceiverSlot::Weapon)
		{
			TestTrue(FString::Printf(TEXT("%s has a magazine and a reload time"), *NameOf(Item.Manifest)),
				Power->Receiver.MagazineSize > 1 && Power->Receiver.ReloadTime > 0.f);
		}
	}
	TestEqual(TEXT("One source"), Sources, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesContentItemsTest, "TypicalShooter.PowerSources.Content.Items",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPowerSourcesContentItemsTest::RunTest(const FString& Parameters)
{
	using namespace PowerSourcesContentTest;
	struct FConverter { FInventoryItemManifest Manifest; EPowerSourceRefill Refill; const TCHAR* Icon; };
	const FConverter Converters[] = {
		{ PowerSourceItems::MakePainConverter(), EPowerSourceRefill::Pain, TEXT("PainConverter") },
		{ PowerSourceItems::MakeEnergyConverter(), EPowerSourceRefill::Battery, TEXT("EnergyConverter") },
		{ PowerSourceItems::MakeSoulConverter(), EPowerSourceRefill::Soul, TEXT("SoulConverter") } };
	int32 LastPower = 0;
	int32 LastCapacity = 0;
	for (const FConverter& Converter : Converters)
	{
		const FPowerGrid_ItemFragment* Power = PowerOf(Converter.Manifest);
		if (!TestTrue(TEXT("A converter is a source"), Power && Power->ItemType == EPowerItemType::Source))
		{
			continue;
		}
		TestEqual(TEXT("Refill kind (R4)"), Power->Source.Refill, Converter.Refill);
		TestTrue(TEXT("Each converter is stronger and holds more than the one before (R4c: souls the most)"),
			Power->Source.Power > LastPower && Power->Source.Capacity > LastCapacity);
		TestEqual(TEXT("Pixel icon by name"), ItemIcons::ForName(NameOf(Converter.Manifest)), FString(Converter.Icon));
		LastPower = Power->Source.Power;
		LastCapacity = Power->Source.Capacity;
	}

	const FInventoryItemManifest Battery = PowerSourceItems::MakeBattery();
	const FPowerResource_ItemFragment* BatteryResource = Battery.GetFragmentOfType<FPowerResource_ItemFragment>();
	TestTrue(TEXT("Battery item (R6)"), BatteryResource && BatteryResource->Kind == EPowerResourceKind::Battery);
	TestEqual(TEXT("Battery icon"), ItemIcons::ForName(NameOf(Battery)), FString(TEXT("Battery")));
	const FInventoryItemManifest Soul = PowerSourceItems::MakeSoul();
	const FPowerResource_ItemFragment* SoulResource = Soul.GetFragmentOfType<FPowerResource_ItemFragment>();
	TestTrue(TEXT("Soul item (R6)"), SoulResource && SoulResource->Kind == EPowerResourceKind::Soul);
	TestEqual(TEXT("Soul icon"), ItemIcons::ForName(NameOf(Soul)), FString(TEXT("Soul")));
	return true;
}

#endif
