// The bench of the item editor (ItemUpgrades R32): counts as the game does, follows the edited asset, rolls loot copies.

#include "Tests/ItemBuildSlotsFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ItemEditor/ItemBench.h"
#include "ItemEditor/ItemBenchText.h"
#include "Loot/LootGenerator.h"
#include "Loot/LootRarity.h"
#include "Tests/ItemExampleContent.h"

namespace ItemEditorBenchTest
{
	using namespace ItemBuildFixture;

	UItemDefinition* Define(const FItem& Item, const TCHAR* Name)
	{
		UItemDefinition* Definition = NewObject<UItemDefinition>();
		Definition->Manifest = Manifest(Item);
		FInfo_ItemFragment Info;
		Info.DisplayName = FText::FromString(Name);
		Definition->Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FInfo_ItemFragment>(Info));
		return Definition;
	}

	/** A gun with 10 damage and a port for ammo on the right, shells that add 5. */
	struct FItems
	{
		FItem Gun{ TEXT("Weapon"), { Port(EHexFace::Right, TEXT("Ammo")) } };
		FItem Shells{ TEXT("Ammo"), {} };
		UItemDefinition* GunAsset = nullptr;
		UItemDefinition* ShellsAsset = nullptr;
		UItemBench* Bench = NewObject<UItemBench>();

		FItems()
		{
			Gun.Own(TEXT("Damage"), 10.f);
			Shells.Give(TEXT("Damage"), 5.f);
			GunAsset = Define(Gun, TEXT("Gun"));
			ShellsAsset = Define(Shells, TEXT("Shells"));
		}

		/** -1 if nothing is counted. */
		float Damage() const { return Bench->GetValues().IsEmpty() ? -1.f : Bench->GetValues()[0].Get(Property(TEXT("Damage"))); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemEditorBenchTest, "TypicalShooter.ItemEditor.Bench.ItemsAroundTheSlot", ItemBuildFixture::Flags)
bool FItemEditorBenchTest::RunTest(const FString& Parameters)
{
	using namespace ItemEditorBenchTest;
	FItems Items;
	const FHhAxialCoord Right(1, 0);
	int32 Counts = 0;
	Items.Bench->OnCounted.AddLambda([&Counts] { ++Counts; });
	Items.Bench->Start(*Items.GunAsset);
	TestEqual(TEXT("The edited item alone"), Items.Damage(), 10.f);
	Items.Bench->Put(Right, *Items.ShellsAsset);
	TestEqual(TEXT("With shells at its port"), Items.Damage(), 15.f);
	TestTrue(TEXT("... they work"), Items.Bench->IsWorking(Right));
	TestEqual(TEXT("Told of both"), Counts, 2);

	Items.Bench->Rotate(UItemBench::GetSlot());
	TestEqual(TEXT("The port turned away"), Items.Damage(), 10.f);
	TestTrue(TEXT("... the shells lie idle"), Items.Bench->Find(Right) && !Items.Bench->IsWorking(Right));
	for (int32 Step = 1; Step < HexFaces::Num; ++Step)
	{
		Items.Bench->Rotate(UItemBench::GetSlot());
	}
	TestEqual(TEXT("A full turn"), Items.Damage(), 15.f);
	TestEqual(TEXT("... is no turn"), Items.Bench->Find(UItemBench::GetSlot()) ? Items.Bench->Find(UItemBench::GetSlot())->Rotation : -1, 0);

	Items.Shells.Build.Contributions[0].Changes[0].Value = 7.f;
	Items.ShellsAsset->Manifest = Manifest(Items.Shells);
	Items.Bench->Refresh();
	TestEqual(TEXT("A changed asset"), Items.Damage(), 17.f);

	Items.Bench->Remove(Right);
	TestEqual(TEXT("Taken away"), Items.Damage(), 10.f);
	TestNull(TEXT("... nothing there"), Items.Bench->Find(Right));
	Items.Bench->Remove(UItemBench::GetSlot());
	TestTrue(TEXT("Nothing to count"), Items.Bench->GetValues().IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemEditorBenchUpgradeTest, "TypicalShooter.ItemEditor.Bench.UpgradeStartsAtABase", ItemBuildFixture::Flags)
bool FItemEditorBenchUpgradeTest::RunTest(const FString& Parameters)
{
	using namespace ItemEditorBenchTest;
	for (const TCHAR* Name : { TEXT("Rockets"), TEXT("Radiator"), TEXT("PowerCell") })
	{
		const UItemDefinition* Upgrade = ItemExampleContent::Load(Name);
		UItemBench* Bench = NewObject<UItemBench>();
		if (TestNotNull(Name, Upgrade))
		{
			Bench->Start(*Upgrade);
			TestTrue(FString(Name) + TEXT(" upgrades something"), Bench->GetNodes().Num() == 2 && Bench->GetItem(1).Definition == Upgrade);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemEditorBenchLootTest, "TypicalShooter.ItemEditor.Bench.LootCopies", ItemBuildFixture::Flags)
bool FItemEditorBenchLootTest::RunTest(const FString& Parameters)
{
	const UItemDefinition* Gauss = ItemExampleContent::Load(TEXT("Gauss"));
	const ULootRarity* Epic = LoadObject<ULootRarity>(nullptr, TEXT("/Game/Items/Rarities/Common/Common/Common/DA_Rarity_Epic.DA_Rarity_Epic"));
	if (!TestNotNull(TEXT("The gauss"), Gauss) || !TestNotNull(TEXT("The epic rarity"), Epic))
	{
		return false;
	}
	UItemBench* Bench = NewObject<UItemBench>();
	Bench->bAsLoot = true;
	Bench->Level = 5;
	Bench->Seed = 42;
	Bench->Rarity = Epic;
	Bench->Start(*Gauss);
	const FInventoryItemManifest Found = LootGenerator::Generate(*Gauss, { 5, 42, Epic });
	const FItemBuild_ItemFragment* Build = Found.GetFragmentOfType<FItemBuild_ItemFragment>();
	const FItemBenchItem* Copy = Bench->Find(UItemBench::GetSlot());
	const FItemBuild_ItemFragment* Benched = Copy ? Copy->Manifest.GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
	if (TestNotNull(TEXT("A copy on the bench"), Benched))
	{
		TestTrue(TEXT("The copy the loot would give"), FItemBuild_ItemFragment::StaticStruct()->CompareScriptStruct(Benched, Build, 0));
	}
	Bench->bAsLoot = false;
	Bench->Refresh();
	Copy = Bench->Find(UItemBench::GetSlot());
	Benched = Copy ? Copy->Manifest.GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
	TestTrue(TEXT("The typical item again"), Benched
		&& FItemBuild_ItemFragment::StaticStruct()->CompareScriptStruct(Benched, Gauss->Manifest.GetFragmentOfType<FItemBuild_ItemFragment>(), 0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemEditorBenchTextTest, "TypicalShooter.ItemEditor.Bench.PartsInWords", ItemBuildFixture::Flags)
bool FItemEditorBenchTextTest::RunTest(const FString& Parameters)
{
	using namespace ItemEditorBenchTest;
	FItems Items;
	Items.Gun.Build.Traits.AddTag(Trait(TEXT("Piercing")));
	Items.GunAsset->Manifest = Define(Items.Gun, TEXT("Gun"))->Manifest;
	Items.Bench->Start(*Items.GunAsset);
	const TArray<FItemBenchLine> Alone = ItemBenchText::GetLines(*Items.Bench, 0);
	if (!TestEqual(TEXT("One number"), Alone.Num(), 1))
	{
		return false;
	}
	TestEqual(TEXT("Its name"), Alone[0].Property.ToString(), GetDefault<UItemBuildSettings>()->FindProperty(Property(TEXT("Damage")))->Name.ToString());
	TestEqual(TEXT("Its value"), Alone[0].Value.ToString(), FString(TEXT("10")));
	TestTrue(TEXT("Its own number needs no parts"), Alone[0].Parts.IsEmpty());
	TestTrue(TEXT("The trait is named"), ItemBenchText::GetTraits(*Items.Bench, 0).ToString().Contains(TEXT("Piercing")));

	Items.Bench->Put(FHhAxialCoord(1, 0), *Items.ShellsAsset);
	const FString Parts = ItemBenchText::GetLines(*Items.Bench, 0)[0].Parts.ToString();
	TestTrue(TEXT("The own part and the giver by name: ") + Parts, Parts.Contains(TEXT("10")) && Parts.Contains(TEXT("Shells")) && Parts.Contains(TEXT("+5")));
	TestEqual(TEXT("The name of an item"), ItemBenchText::GetName(*Items.Bench, 1).ToString(), FString(TEXT("Shells")));
	return true;
}

#endif
