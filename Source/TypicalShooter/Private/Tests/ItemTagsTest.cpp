// What an item is (ItemUpgrades R54a): tags of one level, several on an item.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InventoryItem.h"
#include "ItemFragment.h"
#include "Items/ItemTags.h"
#include "Shop/JunkPrice.h"
#include "Tests/InventoryTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemTagsTest, "TypicalShooter.Items.Tags.SeveralOnAnItem", InventoryCoreTest::Flags)
bool FItemTagsTest::RunTest(const FString& Parameters)
{
	InventoryCoreTest::FFixture F;
	FInventoryItemManifest Manifest = InventoryCoreTest::NamedManifest(TEXT("Soul"));
	TestFalse(TEXT("An item without tags"), ItemTags::Has(Manifest, ItemTags::Item_Kind_Junk));
	FTags_ItemFragment Tags;
	Tags.Tags.AddTag(ItemTags::Item_Kind_Junk);
	Tags.Tags.AddTag(ItemTags::Item_Kind_Soul);
	Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FTags_ItemFragment>(Tags));
	UInventoryItem* Soul = F.Inventory->AddItem(Manifest, FHhAxialCoord(0, 0));
	TestTrue(TEXT("A soul is junk and a soul"), ItemTags::Has(Soul, ItemTags::Item_Kind_Junk) && ItemTags::Has(Soul, ItemTags::Item_Kind_Soul));
	TestFalse(TEXT("... and no chrome"), ItemTags::Has(Soul, ItemTags::Item_Kind_Chrome));
	TestFalse(TEXT("No item has no tags"), ItemTags::Has(nullptr, ItemTags::Item_Kind_Junk));
	TestEqual(TEXT("A price in any junk takes it"), JunkPrice::PickPayment({{ItemTags::Item_Kind_Junk, 1}}, {Soul}).Num(), 1);
	TestTrue(TEXT("... one in chrome does not"), JunkPrice::PickPayment({{ItemTags::Item_Kind_Chrome, 1}}, {Soul}).IsEmpty());
	return true;
}

#endif
