// Content of the power sources (power sources R6, R16, R17), as authored: the starting set (BP_FirstPersonCharacter) runs
// on a pain converter (no endless source left) and its weapons have magazines; the battery, the soul and the junk the
// game hands out (Project Settings -> Game -> Game Items) are items of their kind with an icon.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InventoryItemManifest.h"
#include "ItemFragment.h"
#include "Items/GameItemSettings.h"
#include "PowerGrid/PowerGridFragment.h"
#include "PowerGrid/PowerResourceFragment.h"
#include "Shop/JunkItems.h"
#include "Tests/StartingItemsTestContent.h"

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

	bool HasIcon(const FInventoryItemManifest& Manifest)
	{
		const FInfo_ItemFragment* Info = Manifest.GetFragmentOfType<FInfo_ItemFragment>();
		return Info && Info->Icon && !Info->DisplayName.IsEmpty();
	}

	void CheckResource(FAutomationTestBase& Test, const FInventoryItemManifest& Manifest, const EPowerResourceKind Kind, const TCHAR* What)
	{
		const FPowerResource_ItemFragment* Resource = Manifest.GetFragmentOfType<FPowerResource_ItemFragment>();
		Test.TestTrue(FString::Printf(TEXT("%s is a resource of its kind (R6)"), What), Resource && Resource->Kind == Kind);
		Test.TestTrue(FString::Printf(TEXT("%s has a name and an icon"), What), HasIcon(Manifest));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesContentLoadoutTest, "TypicalShooter.PowerSources.Content.StartingLoadout",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPowerSourcesContentLoadoutTest::RunTest(const FString& Parameters)
{
	using namespace PowerSourcesContentTest;
	int32 Sources = 0;
	int32 Weapons = 0;
	for (const FStartingInventoryItem& Item : StartingItemsTest::Get())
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
			++Weapons;
			TestTrue(FString::Printf(TEXT("%s has a magazine and a reload time"), *NameOf(Item.Manifest)),
				Power->Receiver.MagazineSize > 1 && Power->Receiver.ReloadTime > 0.f);
		}
	}
	TestEqual(TEXT("One source"), Sources, 1);
	TestTrue(TEXT("A weapon"), Weapons > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesContentItemsTest, "TypicalShooter.PowerSources.Content.Items",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPowerSourcesContentItemsTest::RunTest(const FString& Parameters)
{
	using namespace PowerSourcesContentTest;
	CheckResource(*this, GameItems::MakeBattery(), EPowerResourceKind::Battery, TEXT("The battery"));
	CheckResource(*this, GameItems::MakeSoul(), EPowerResourceKind::Soul, TEXT("The soul"));
	for (int32 Kind = 0; Kind < JunkItems::KindCount; ++Kind)
	{
		const FInventoryItemManifest Junk = GameItems::MakeJunk(static_cast<EJunkKind>(Kind));
		TestTrue(FString::Printf(TEXT("Junk of kind %d exists with a name and an icon"), Kind), HasIcon(Junk));
	}
	return true;
}

#endif
