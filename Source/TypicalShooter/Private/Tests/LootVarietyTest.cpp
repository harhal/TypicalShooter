// Loot rolled from an item asset (ItemUpgrades R29): its numbers and ports vary, one seed is one item.

#include "Tests/ItemBuildSlotsFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ItemBuild/ItemBuildText.h"
#include "Loot/LootGenerator.h"
#include "Loot/LootOriginFragment.h"
#include "Loot/LootRarity.h"
#include "Loot/LootSettings.h"
#include "Loot/LootTable.h"
#include "Loot/LootVarietyFragment.h"

namespace LootVarietyTest
{
	using namespace ItemBuildFixture;

	void Vary(FLootVariety_ItemFragment& Variety, const TCHAR* Name, const FLootFloatRange& Share)
	{
		FLootPropertyVariety& Added = Variety.Numbers.AddDefaulted_GetRef();
		Added.Property = Property(Name);
		Added.Share = Share;
	}

	UItemDefinition* Define(const FItem& Item, const FLootVariety_ItemFragment& Variety)
	{
		UItemDefinition* Definition = NewObject<UItemDefinition>();
		Definition->Manifest = Manifest(Item);
		Definition->Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FLootVariety_ItemFragment>(Variety));
		return Definition;
	}

	/** Gives 100 power and has 10 damage of its own. */
	FItem MakeRockets()
	{
		FItem Item(TEXT("Ammo"), { Port(EHexFace::Right, TEXT("Power")) });
		Item.Own(TEXT("Damage"), 10.f);
		Item.Own(TEXT("Range"), 500.f);
		Item.Give(TEXT("Power"), 100.f).Conditions.Add(AtLeast(TEXT("Damage"), 10.f));
		return Item;
	}

	FItemBuild_ItemFragment Roll(const UItemDefinition& Definition, const int32 Level, const int32 Seed)
	{
		const FInventoryItemManifest Item = LootGenerator::Generate(Definition, { Level, Seed });
		const FItemBuild_ItemFragment* Build = Item.GetFragmentOfType<FItemBuild_ItemFragment>();
		return Build ? *Build : FItemBuild_ItemFragment();
	}

	float Own(const FItemBuild_ItemFragment& Build, const TCHAR* Name)
	{
		const FItemOwnProperty* Found = Build.FindProperty(Property(Name));
		return Found ? Found->Value : -1.f;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootVarietyNumbersTest, "TypicalShooter.Loot.Generator.ItemNumbers", ItemBuildFixture::Flags)
bool FLootVarietyNumbersTest::RunTest(const FString& Parameters)
{
	using namespace LootVarietyTest;
	FLootVariety_ItemFragment Variety;
	Vary(Variety, TEXT("Damage"), FLootFloatRange(1.f, 1.f, true));
	Vary(Variety, TEXT("Power"), FLootFloatRange(1.f, 2.f));
	const UItemDefinition* Definition = Define(MakeRockets(), Variety);

	const FItemPropertyInfo* Info = GetDefault<UItemBuildSettings>()->FindProperty(Property(TEXT("Power")));
	TSet<float> Powers;
	for (int32 Seed = 0; Seed < 20; ++Seed)
	{
		const FItemBuild_ItemFragment Item = Roll(*Definition, 1, Seed);
		if (!TestEqual(TEXT("The contribution is there"), Item.Contributions.Num(), 1))
		{
			return false;
		}
		const float Power = Item.Contributions[0].Changes[0].Value;
		TestTrue(FString::Printf(TEXT("Power %.1f within the range"), Power), Power >= 100.f && Power <= 200.f);
		TestEqual(TEXT("The number is what the text says, not a hidden fraction"), Power, FCString::Atof(*Info->Format(Power).ToString().Replace(TEXT(","), TEXT(""))), 0.0001f);
		TestEqual(TEXT("The same seed, the same item"), Roll(*Definition, 1, Seed).Contributions[0].Changes[0].Value, Power);
		TestEqual(TEXT("What does not vary stays"), Own(Item, TEXT("Range")), 500.f);
		TestEqual(TEXT("A condition stays"), Item.Contributions[0].Conditions[0].Minimum, 10.f);
		Powers.Add(Power);
	}
	TestTrue(TEXT("Different seeds, different items"), Powers.Num() > 5);

	const float Multiplier = GetDefault<ULootSettings>()->GetLevelMultiplier(50);
	TestEqual(TEXT("A number that grows with the level"), Own(Roll(*Definition, 50, 3), TEXT("Damage")), FMath::RoundToFloat(10.f * Multiplier), 0.5f);
	TestEqual(TEXT("... and one that does not"), Roll(*Definition, 50, 3).Contributions[0].Changes[0].Value, Roll(*Definition, 1, 3).Contributions[0].Changes[0].Value);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootVarietyPortsTest, "TypicalShooter.Loot.Generator.ItemPorts", ItemBuildFixture::Flags)
bool FLootVarietyPortsTest::RunTest(const FString& Parameters)
{
	using namespace LootVarietyTest;
	const auto Layout = [](const EHexFace Face, const float Weight)
	{
		FLootPortLayout Made;
		Made.Ports = { Port(Face, TEXT("Radiator")) };
		Made.Weight = Weight;
		return Made;
	};
	FLootVariety_ItemFragment Variety;
	Variety.PortLayouts = { Layout(EHexFace::Left, 1.f), Layout(EHexFace::TopLeft, 1.f), Layout(EHexFace::TopRight, 0.f) };
	const UItemDefinition* Definition = Define(MakeRockets(), Variety);
	TSet<EHexFace> Faces;
	for (int32 Seed = 0; Seed < 30; ++Seed)
	{
		const FItemBuild_ItemFragment Item = Roll(*Definition, 1, Seed);
		if (TestEqual(TEXT("The ports of one layout"), Item.Ports.Num(), 1))
		{
			Faces.Add(Item.Ports[0].Face);
		}
	}
	TestTrue(TEXT("Every layout with a weight comes up, no other"), Faces.Num() == 2 && Faces.Contains(EHexFace::Left) && Faces.Contains(EHexFace::TopLeft));

	const FItemBuild_ItemFragment Same = Roll(*Define(MakeRockets(), FLootVariety_ItemFragment()), 1, 1);
	TestTrue(TEXT("Without layouts the item's own ports"), Same.Ports.Num() == 1 && Same.Ports[0].Face == EHexFace::Right);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootVarietyTableTest, "TypicalShooter.Loot.Table.ItemAssets", ItemBuildFixture::Flags)
bool FLootVarietyTableTest::RunTest(const FString& Parameters)
{
	using namespace LootVarietyTest;
	const UItemDefinition* Definition = Define(MakeRockets(), FLootVariety_ItemFragment());
	const ULootRarity* Rarity = NewObject<ULootRarity>();
	ULootTable* Table = NewObject<ULootTable>();
	Table->ItemCount = FLootIntRange(1, 1);
	Table->Templates.AddDefaulted_GetRef().Template = Definition;
	Table->Rarities.AddDefaulted_GetRef().Rarity = Rarity;
	const TArray<FInventoryItemManifest> Items = Table->Roll(7, 3);
	if (!TestEqual(TEXT("One item"), Items.Num(), 1))
	{
		return false;
	}
	TestNull(TEXT("The variety is spent"), Items[0].GetFragmentOfType<FLootVariety_ItemFragment>());
	const FLootOrigin_ItemFragment* Origin = Items[0].GetFragmentOfType<FLootOrigin_ItemFragment>();
	if (TestNotNull(TEXT("The item knows where it is from"), Origin))
	{
		TestTrue(TEXT("Its asset, rarity and level"), Origin->Template == Definition && Origin->Rarity == Rarity && Origin->Level == 7);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildTextTest, "TypicalShooter.ItemBuild.Text.NumbersInTheDescription", ItemBuildFixture::Flags)
bool FItemBuildTextTest::RunTest(const FString& Parameters)
{
	using namespace LootVarietyTest;
	const FItemBuild_ItemFragment Build = MakeRockets().Build;
	const auto Written = [](const TCHAR* Name, const float Value) { return GetDefault<UItemBuildSettings>()->FindProperty(Property(Name))->Format(Value).ToString(); };
	TestEqual(TEXT("What the item gives and its own number"),
		ItemBuildText::Describe(INVTEXT("Gives {Power}, hits for {Damage}."), Build).ToString(),
		FString::Printf(TEXT("Gives %s, hits for %s."), *Written(TEXT("Power"), 100.f), *Written(TEXT("Damage"), 10.f)));

	FInventoryItemManifest Whole = Manifest(MakeRockets());
	FInfo_ItemFragment Info;
	Info.Description = INVTEXT("{Power}");
	Whole.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FInfo_ItemFragment>(Info));
	TestEqual(TEXT("The item on the screen has them"), Whole.ManifestItem(GetTransientPackage())->GetItemDescription().ToString(), Written(TEXT("Power"), 100.f));
	return true;
}

#endif
