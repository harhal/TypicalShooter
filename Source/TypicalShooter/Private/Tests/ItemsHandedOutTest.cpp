// The battery, the soul and the junk the game hands out (Project Settings -> Game -> Game Items), as authored: items of their kind
// with a name and an icon.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InventoryItemManifest.h"
#include "ItemFragment.h"
#include "Items/GameItemSettings.h"
#include "Items/PowerResourceFragment.h"
#include "Shop/JunkItems.h"

namespace ItemsHandedOutTest
{
	bool HasIcon(const FInventoryItemManifest& Manifest)
	{
		const FInfo_ItemFragment* Info = Manifest.GetFragmentOfType<FInfo_ItemFragment>();
		return Info && Info->Icon && !Info->DisplayName.IsEmpty();
	}

	void CheckResource(FAutomationTestBase& Test, const FInventoryItemManifest& Manifest, const EPowerResourceKind Kind, const TCHAR* What)
	{
		const FPowerResource_ItemFragment* Resource = Manifest.GetFragmentOfType<FPowerResource_ItemFragment>();
		Test.TestTrue(FString::Printf(TEXT("%s is a resource of its kind"), What), Resource && Resource->Kind == Kind);
		Test.TestTrue(FString::Printf(TEXT("%s has a name and an icon"), What), HasIcon(Manifest));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemsHandedOutTest, "TypicalShooter.Items.Content.HandedOut",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FItemsHandedOutTest::RunTest(const FString& Parameters)
{
	using namespace ItemsHandedOutTest;
	CheckResource(*this, GameItems::MakeBattery(), EPowerResourceKind::Battery, TEXT("The battery"));
	CheckResource(*this, GameItems::MakeSoul(), EPowerResourceKind::Soul, TEXT("The soul"));
	for (const FJunkKindOdds& Odds : GameItems::GetJunkOdds())
	{
		TestTrue(Odds.Kind.ToString() + TEXT(": exists with a name and an icon"), HasIcon(GameItems::MakeJunk(Odds.Kind)));
	}
	return true;
}

#endif
