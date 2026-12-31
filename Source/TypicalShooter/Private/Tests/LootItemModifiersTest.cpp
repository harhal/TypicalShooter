// What the rarity of an item adds to the item itself (ItemUpgrades R30).

#include "Tests/ItemBuildSlotsFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Loot/LootGenerator.h"
#include "Loot/LootSettings.h"
#include "Loot/LootTags.h"
#include "Loot/LootVarietyFragment.h"
#include "Misc/DataValidation.h"
#include "Tests/LootTestFixture.h"

namespace LootItemModifiersTest
{
	using namespace ItemBuildFixture;
	using LootTestFixture::MakeRarity;

	ULootModifier* MakeAddition(const FItem& Added, const int32 Tier = 1)
	{
		ULootModifier* Modifier = LootTestFixture::MakeModifier(Tier, LootTags::Loot_Modifier);
		Modifier->Addition.Properties = Added.Build.Properties;
		Modifier->Addition.Traits = Added.Build.Traits;
		Modifier->Addition.Rules = Added.Build.Rules;
		Modifier->Addition.Contributions = Added.Build.Contributions;
		return Modifier;
	}

	void Vary(ULootModifier& Modifier, const TCHAR* Name, const FLootFloatRange& Share)
	{
		FLootPropertyVariety& Added = Modifier.Addition.Numbers.AddDefaulted_GetRef();
		Added.Property = Property(Name);
		Added.Share = Share;
	}

	FItemBaseRule ShareRule(const TCHAR* Name, const float Share)
	{
		FItemBaseRule Rule;
		Rule.Contribution.Changes.Add(Change(Name, Share, EItemContributionKind::Share));
		return Rule;
	}

	/** 10 damage, its text says so. */
	FItem MakeGun()
	{
		FItem Gun(TEXT("Weapon"), { Port(EHexFace::Right, TEXT("Radiator")) });
		Gun.Own(TEXT("Damage"), 10.f);
		return Gun;
	}

	UItemDefinition* Define(const FItem& Item, std::initializer_list<const ULootModifier*> Pool)
	{
		UItemDefinition* Definition = NewObject<UItemDefinition>();
		Definition->Manifest = Manifest(Item);
		FInfo_ItemFragment Info;
		Info.Description = INVTEXT("Hits for {Damage}.");
		Definition->Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FInfo_ItemFragment>(Info));
		FLootVariety_ItemFragment Variety;
		for (const ULootModifier* Modifier : Pool)
		{
			Variety.Modifiers.AddDefaulted_GetRef().Modifier = Modifier;
		}
		Definition->Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FLootVariety_ItemFragment>(Variety));
		return Definition;
	}

	const ULootRarity* Rarity(const int32 SlotCount)
	{
		ULootRarity* Made = NewObject<ULootRarity>();
		Made->Slots.SetNum(SlotCount);
		return Made;
	}

	FItemBuild_ItemFragment BuildOf(const FInventoryItemManifest& Item)
	{
		const FItemBuild_ItemFragment* Build = Item.GetFragmentOfType<FItemBuild_ItemFragment>();
		return Build ? *Build : FItemBuild_ItemFragment();
	}

	float Own(const FItemBuild_ItemFragment& Build, const TCHAR* Name)
	{
		const FItemOwnProperty* Found = Build.FindProperty(Property(Name));
		return Found ? Found->Value : -1.f;
	}

	FString Written(const TCHAR* Name, const float Value)
	{
		return GetDefault<UItemBuildSettings>()->FindProperty(Property(Name))->Format(Value).ToString();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootItemModifiersAddTest, "TypicalShooter.Loot.Modifiers.AddedToTheItem", ItemBuildFixture::Flags)
bool FLootItemModifiersAddTest::RunTest(const FString& Parameters)
{
	using namespace LootItemModifiersTest;
	FItem Added(TEXT("Weapon"), {});
	Added.Own(TEXT("Damage"), 5.f);
	Added.Own(TEXT("CritChance"), 20.f);
	Added.Build.Traits.AddTag(Trait(TEXT("Piercing")));
	Added.Build.Rules.Add(ShareRule(TEXT("Damage"), 0.5f));
	Added.Give(TEXT("Power"), 30.f);
	const ULootModifier* Modifier = MakeAddition(Added);
	const UItemDefinition* Gun = Define(MakeGun(), { Modifier });

	const FInventoryItemManifest Item = LootGenerator::Generate(*Gun, { 1, 1, Rarity(1) });
	const FItemBuild_ItemFragment Build = BuildOf(Item);
	TestEqual(TEXT("A number the item has grows"), Own(Build, TEXT("Damage")), 15.f);
	TestEqual(TEXT("... and stays one number"), Build.Properties.Num(), 2);
	TestEqual(TEXT("A number it had not becomes its own"), Own(Build, TEXT("CritChance")), 20.f);
	TestTrue(TEXT("The trait"), Build.Traits.HasTagExact(Trait(TEXT("Piercing"))));
	TestTrue(TEXT("What it gives a base"), Build.Contributions.Num() == 1 && Build.Contributions[0].Roles.HasTagExact(Role(TEXT("Weapon"))));
	TestTrue(TEXT("The ports and roles stay"), Build.Ports.Num() == 1 && Build.Roles.Num() == 1);

	const FItemBuildPlacement Placed{ FHhAxialCoord(0, 0), 0, &Build };
	const TArray<FItemBuildValues> Values = SolveFrom({ Placed });
	TestEqual(TEXT("The rule works in the slot"), Values.Num() == 1 ? Values[0].Get(Property(TEXT("Damage"))) : 0.f, 22.5f);

	const FLootOrigin_ItemFragment* Origin = LootTestFixture::OriginOf(Item);
	TestTrue(TEXT("The item knows its modifiers"), Origin && Origin->Modifiers.Num() == 1 && Origin->Modifiers[0] == Modifier);
	TestEqual(TEXT("Without a rarity nothing is added"), Own(BuildOf(LootGenerator::Generate(*Gun, { 1, 1 })), TEXT("Damage")), 10.f);
	TestEqual(TEXT("The asset itself stays"), Own(BuildOf(Gun->Manifest), TEXT("Damage")), 10.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootItemModifiersNumbersTest, "TypicalShooter.Loot.Modifiers.NumbersVary", ItemBuildFixture::Flags)
bool FLootItemModifiersNumbersTest::RunTest(const FString& Parameters)
{
	using namespace LootItemModifiersTest;
	FItem Added(TEXT("Weapon"), {});
	Added.Own(TEXT("CritChance"), 10.f);
	Added.Own(TEXT("Damage"), 4.f);
	ULootModifier* Modifier = MakeAddition(Added);
	Vary(*Modifier, TEXT("CritChance"), FLootFloatRange(1.f, 2.f));
	Vary(*Modifier, TEXT("Damage"), FLootFloatRange(1.f, 1.f, true));
	const UItemDefinition* Gun = Define(MakeGun(), { Modifier });

	TSet<float> Chances;
	for (int32 Seed = 0; Seed < 20; ++Seed)
	{
		const float Chance = Own(BuildOf(LootGenerator::Generate(*Gun, { 1, Seed, Rarity(1) })), TEXT("CritChance"));
		TestTrue(FString::Printf(TEXT("Crit chance %.1f within the range"), Chance), Chance >= 10.f && Chance <= 20.f);
		TestEqual(TEXT("The same seed, the same item"), Own(BuildOf(LootGenerator::Generate(*Gun, { 1, Seed, Rarity(1) })), TEXT("CritChance")), Chance);
		Chances.Add(Chance);
	}
	TestTrue(TEXT("Different seeds, different numbers"), Chances.Num() > 5);

	const float Multiplier = GetDefault<ULootSettings>()->GetLevelMultiplier(50);
	TestEqual(TEXT("Only the added number grows with the level, not the item's"),
		Own(BuildOf(LootGenerator::Generate(*Gun, { 50, 1, Rarity(1) })), TEXT("Damage")), 10.f + 4.f * Multiplier, 0.1f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootItemModifiersTextTest, "TypicalShooter.Loot.Modifiers.WrittenInTheDescription", ItemBuildFixture::Flags)
bool FLootItemModifiersTextTest::RunTest(const FString& Parameters)
{
	using namespace LootItemModifiersTest;
	FItem Sharp(TEXT("Weapon"), {});
	Sharp.Own(TEXT("Damage"), 5.f);
	ULootModifier* Flat = MakeAddition(Sharp);
	Flat->DescriptionLine = INVTEXT("+{Damage} damage");
	FItem Heavy(TEXT("Weapon"), {});
	Heavy.Build.Rules.Add(ShareRule(TEXT("Damage"), 0.2f));
	ULootModifier* Share = MakeAddition(Heavy, 2);
	Share->DescriptionLine = INVTEXT("+{Damage} more");
	const UItemDefinition* Gun = Define(MakeGun(), { Flat, Share });

	const FInventoryItemManifest Item = LootGenerator::Generate(*Gun, { 1, 1, MakeRarity({ { 1, FGameplayTag() }, { 2, FGameplayTag() } }) });
	const TArray<FText> Lines = {
		FText::FromString(FString::Printf(TEXT("Hits for %s."), *Written(TEXT("Damage"), 15.f))),
		FText::FromString(FString::Printf(TEXT("+%s damage"), *Written(TEXT("Damage"), 5.f))),
		FText::FromString(FString::Printf(TEXT("+%s more"), *FText::AsPercent(0.2f).ToString())) };
	TestEqual(TEXT("The item with what it got, then a line a modifier"), Item.ManifestItem(GetTransientPackage())->GetItemDescription().ToString(),
		FText::Join(GetDefault<ULootSettings>()->LineSeparator, Lines).ToString());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootItemModifiersValidTest, "TypicalShooter.Loot.Modifiers.EmptyOneIsInvalid", ItemBuildFixture::Flags)
bool FLootItemModifiersValidTest::RunTest(const FString& Parameters)
{
	using namespace LootItemModifiersTest;
	const auto IsValid = [](const ULootModifier* Modifier)
	{
		FDataValidationContext Context;
		return Modifier->IsDataValid(Context) != EDataValidationResult::Invalid;
	};
	FItem Added(TEXT("Weapon"), {});
	Added.Own(TEXT("Damage"), 5.f);
	ULootModifier* Modifier = MakeAddition(Added);
	TestFalse(TEXT("Nothing tells the player what it does"), IsValid(Modifier));
	Modifier->DescriptionLine = INVTEXT("+{Damage} damage");
	TestTrue(TEXT("Adds something and says so"), IsValid(Modifier));
	Modifier->Addition.Properties.Empty();
	TestFalse(TEXT("Adds nothing"), IsValid(Modifier));
	return true;
}

#endif
