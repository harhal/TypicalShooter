// What the item panel says about an item's place in the builds (ItemUpgrades R39).

#include "Tests/ItemBuildSlotsFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ItemBuild/ItemBuildSettings.h"
#include "Items/ItemTags.h"
#include "Shooting/ShootingTags.h"
#include "Tests/SlateTreeTestUtils.h"
#include "UI/ItemInfo/ItemInfoDisplay.h"
#include "UI/Slate/InventoryItemInfo.h"
#include "UI/Widget/InventoryItemInfoWidget.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Text/STextBlock.h"

namespace ItemInfoTest
{
	using namespace ItemBuildFixture;

	FItem MakeGun()
	{
		FItem Gun(TEXT("Weapon"), { Port(EHexFace::Right, TEXT("Ammo")) });
		Gun.Own(TEXT("Damage"), 10.f);
		Gun.Own(TEXT("ExplosionDamage"), 0.f);
		return Gun;
	}

	/** Gives 5 damage always and 100 explosion damage from 300 power; takes power at its right face. */
	FItem MakeRockets()
	{
		FItem Rockets(TEXT("Ammo"), { Port(EHexFace::Right, TEXT("Power")) });
		Rockets.Own(TEXT("Power"), 100.f);
		Rockets.Give(TEXT("Damage"), 5.f);
		Rockets.Give(TEXT("ExplosionDamage"), 100.f).Conditions.Add(AtLeast(TEXT("Power"), 300.f));
		return Rockets;
	}

	struct FInfoFixture : FBuildsFixture
	{
		FInfoFixture() : FBuildsFixture(MakeGun()) {}

		UInventoryItem* PutNamed(const TCHAR* Name, const FItem& Item, const int32 Q, const int32 R) const
		{
			FInventoryItemManifest Named = InventoryCoreTest::NamedManifest(Name);
			Named.Fragments.Append(Manifest(Item).Fragments);
			return Inventory->AddItem(Named, FHhAxialCoord(Q, R));
		}

		FItemInfoDisplay Describe(const UInventoryItem* Item) const { return ItemInfoDisplay::Build(*Item, Builds); }
	};

	const FItemInfoNumber* FindNumber(const FItemInfoDisplay& Display, const TCHAR* Name)
	{
		const FText& Shown = GetDefault<UItemBuildSettings>()->FindProperty(Property(Name))->Name;
		return Display.Numbers.FindByPredicate([&Shown](const FItemInfoNumber& Each) { return Each.Name.EqualTo(Shown); });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemInfoNumbersTest, "TypicalShooter.Inventory.UI.Info.NumbersWithTheirParts", ItemBuildFixture::Flags)
bool FItemInfoNumbersTest::RunTest(const FString& Parameters)
{
	using namespace ItemInfoTest;
	const FInfoFixture F;
	const UInventoryItem* Gun = F.PutNamed(TEXT("Gauss"), MakeGun(), 0, 0);
	const FItemInfoDisplay Alone = F.Describe(Gun);
	const FItemInfoNumber* Damage = FindNumber(Alone, TEXT("Damage"));
	TestTrue(TEXT("An unchanged number has no parts"), Damage && Damage->Value.ToString() == TEXT("10") && Damage->Parts.IsEmpty());
	TestNull(TEXT("A zero nobody has changed is left out"), FindNumber(Alone, TEXT("ExplosionDamage")));

	F.PutNamed(TEXT("Rockets"), MakeRockets(), 1, 0);
	const FItemInfoDisplay Built = F.Describe(Gun);
	Damage = FindNumber(Built, TEXT("Damage"));
	if (TestNotNull(TEXT("The damage"), Damage))
	{
		TestEqual(TEXT("With the upgrade"), Damage->Value.ToString(), FString(TEXT("15")));
		const FString Parts = Damage->Parts.ToString();
		TestTrue(TEXT("The parts name the giver: ") + Parts, Parts.Contains(TEXT("10")) && Parts.Contains(TEXT("Rockets")) && Parts.Contains(TEXT("+5")));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemInfoMinorTest, "TypicalShooter.Inventory.UI.Info.MinorNumbersOnlyWhenChanged", ItemBuildFixture::Flags)
bool FItemInfoMinorTest::RunTest(const FString& Parameters)
{
	using namespace ItemInfoTest;
	const FItemPropertyInfo* Minor = GetDefault<UItemBuildSettings>()->Properties.FindByPredicate([](const FItemPropertyInfo& Info) { return Info.bMinor; });
	if (!TestNotNull(TEXT("A minor property"), Minor))
	{
		return false;
	}
	const FString Name = Minor->Property.GetTagLeafName().ToString();
	const FInfoFixture F;
	FItem Gun = MakeGun();
	Gun.Own(*Name, 7.f);
	const UInventoryItem* GunItem = F.PutNamed(TEXT("Gauss"), Gun, 0, 0);
	TestNull(TEXT("Left out while it is the item's own"), FindNumber(F.Describe(GunItem), *Name));
	FItem Shells(TEXT("Ammo"), {});
	Shells.Give(*Name, 3.f);
	F.PutNamed(TEXT("Shells"), Shells, 1, 0);
	TestNotNull(TEXT("Shown once an upgrade changes it"), FindNumber(F.Describe(GunItem), *Name));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemInfoGainsTest, "TypicalShooter.Inventory.UI.Info.ConditionsWithPresentNumbers", ItemBuildFixture::Flags)
bool FItemInfoGainsTest::RunTest(const FString& Parameters)
{
	using namespace ItemInfoTest;
	const FInfoFixture F;
	const UInventoryItem* Rockets = F.PutNamed(TEXT("Rockets"), MakeRockets(), 1, 0);
	const FItemInfoDisplay Weak = F.Describe(Rockets);
	if (!TestEqual(TEXT("Only what depends on a condition"), Weak.Gains.Num(), 1))
	{
		return false;
	}
	TestTrue(TEXT("What it gives"), Weak.Gains[0].Gives.ToString().Contains(TEXT("+100")));
	const FString Needs = Weak.Gains[0].Needs.ToString();
	TestTrue(TEXT("The present and the needed number: ") + Needs, Needs.Contains(TEXT("100")) && Needs.Contains(TEXT("300")));
	TestFalse(TEXT("... not enough"), Weak.Gains[0].bWorks);

	FItem Battery(TEXT("Power"), {});
	Battery.Give(TEXT("Power"), 200.f);
	F.PutNamed(TEXT("Battery"), Battery, 2, 0);
	TestTrue(TEXT("Enough: given"), F.Describe(Rockets).Gains[0].bWorks);

	const UInventoryItem* Idle = F.PutNamed(TEXT("Rockets"), MakeRockets(), 0, 3);
	TestFalse(TEXT("An item that works nowhere gives nothing"), F.Describe(Idle).Gains[0].bWorks);
	TestNotNull(TEXT("... and shows its own numbers"), FindNumber(F.Describe(Idle), TEXT("Power")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemInfoCompactTest, "TypicalShooter.Inventory.UI.Info.CompactTakesLessRoom", ItemBuildFixture::Flags)
bool FItemInfoCompactTest::RunTest(const FString& Parameters)
{
	FItemInfoDisplay Display;
	Display.Numbers.Add({ INVTEXT("Damage"), INVTEXT("15"), INVTEXT("own +10, Rockets +5") });
	bool bCompact = false;
	const TSharedRef<SInventoryItemInfo> Panel = SNew(SInventoryItemInfo).IconSize(100.f).InfoWidth(300.f).Compact_Lambda([&bCompact]() { return bCompact; });
	Panel->SetCount(1);
	Panel->SetBuildInfo(Display);
	const auto GetHeight = [&Panel]()
	{
		Panel->MarkPrepassAsDirty();
		Panel->SlatePrepass(1.f);
		return Panel->GetDesiredSize().Y;
	};
	const float Whole = GetHeight();
	bCompact = true;
	TestTrue(TEXT("No icon and no parts beside a container"), GetHeight() < Whole - 100.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemInfoPanelTest, "TypicalShooter.Inventory.UI.Info.PanelFollowsTheBuild", ItemBuildFixture::Flags)
bool FItemInfoPanelTest::RunTest(const FString& Parameters)
{
	using namespace ItemInfoTest;
	const FInfoFixture F;
	UInventoryItem* Gun = F.PutNamed(TEXT("Gauss"), MakeGun(), 0, 0);
	const TStrongObjectPtr<UInventoryItemInfoWidget> Widget(NewObject<UInventoryItemInfoWidget>());
	Widget->TakeWidget();
	Widget->SetItem(Gun);
	const SInventoryItemInfo& Panel = *Widget->GetSlateInfo();
	const auto ShownDamage = [&Panel]()
	{
		const FItemInfoNumber* Damage = FindNumber(Panel.GetBuildInfo(), TEXT("Damage"));
		return Damage ? Damage->Value.ToString() : FString();
	};
	TestEqual(TEXT("The number of the item"), ShownDamage(), FString(TEXT("10")));
	const FItemRoleInfo* Weapon = GetDefault<UItemBuildSettings>()->FindRole(Role(TEXT("Weapon")));
	TestTrue(TEXT("Its role"), Panel.GetBuildInfo().Roles.Num() == 1 && Panel.GetBuildInfo().Roles[0].Name.EqualTo(Weapon->Name));

	F.PutNamed(TEXT("Rockets"), MakeRockets(), 1, 0);
	TestEqual(TEXT("An upgrade is connected: the panel is up to date"), ShownDamage(), FString(TEXT("15")));
	Widget->SetItem(nullptr);
	TestTrue(TEXT("No item: nothing"), Panel.GetBuildInfo().Numbers.IsEmpty() && Panel.GetBuildInfo().Roles.IsEmpty());
	Widget->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemInfoTagsTest, "TypicalShooter.Inventory.UI.Info.TagsInWords", ItemBuildFixture::Flags)
bool FItemInfoTagsTest::RunTest(const FString& Parameters)
{
	using namespace ItemInfoTest;
	const UItemBuildSettings& Settings = *GetDefault<UItemBuildSettings>();
	const FText Pierces = Settings.FindTrait(ShootingTags::Damage_Trait_Piercing)->Name;
	const FText Chrome = Settings.FindLook(ItemTags::Item_Kind_Chrome)->Name;
	const FText Ammo = Settings.FindRole(Role(TEXT("Ammo")))->Name;
	const FInfoFixture F;
	FItem Gun(TEXT("Weapon"), { Port(EHexFace::Right, TEXT("Ammo")), Port(EHexFace::Left, TEXT("Ammo")) });
	Gun.Build.Ports.AddDefaulted_GetRef().Resource = ItemTags::Item_Kind_Soul;
	const UInventoryItem* GunItem = F.PutNamed(TEXT("Gauss"), Gun, 0, 0);
	const FItemInfoDisplay Alone = F.Describe(GunItem);
	TestTrue(TEXT("What the outputs take, each once"), Alone.Ports.Num() == 2 && Alone.Ports[0].Name.EqualTo(Ammo)
		&& Alone.Ports[1].Name.EqualTo(Settings.FindLook(ItemTags::Item_Kind_Soul)->Name));
	TestTrue(TEXT("No traits, no kinds"), Alone.Traits.IsEmpty() && Alone.Kinds.IsEmpty());

	FItem Needles(TEXT("Ammo"), {});
	Needles.Give(TEXT("Damage"), 1.f).Traits.Added.AddTag(ShootingTags::Damage_Trait_Piercing);
	F.PutNamed(TEXT("Needles"), Needles, 1, 0);
	const FItemInfoDisplay Built = F.Describe(GunItem);
	TestTrue(TEXT("A trait of an upgrade, in words"), Built.Traits.Num() == 1 && Built.Traits[0].EqualTo(Pierces));

	FInventoryItemManifest Junk = InventoryCoreTest::NamedManifest(TEXT("Cable"));
	FTags_ItemFragment Tags;
	Tags.Tags.AddTag(ItemTags::Item_Kind_Chrome);
	Junk.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FTags_ItemFragment>(Tags));
	const FItemInfoDisplay Cable = F.Describe(F.Inventory->AddItem(Junk, FHhAxialCoord(0, 3)));
	TestTrue(TEXT("What an item without a build is"), Cable.Kinds.Num() == 1 && Cable.Kinds[0].Name.EqualTo(Chrome));

	const TSharedRef<SInventoryItemInfo> Panel = SNew(SInventoryItemInfo).IconSize(100.f).InfoWidth(300.f);
	const auto Shows = [&Panel](const FText& Name)
	{
		TArray<TSharedRef<SWidget>> Texts;
		SlateTreeTestUtils::CollectOfType(Panel, TEXT("STextBlock"), Texts);
		return Texts.ContainsByPredicate([&Name](const TSharedRef<SWidget>& Text) { return StaticCastSharedRef<STextBlock>(Text)->GetText().EqualTo(Name); });
	};
	Panel->SetBuildInfo(Built);
	TestTrue(TEXT("The panel names the output and the trait"), Shows(Ammo) && Shows(Pierces));
	Panel->SetBuildInfo(Cable);
	TestTrue(TEXT("... and the kind"), Shows(Chrome));
	return true;
}

#endif
