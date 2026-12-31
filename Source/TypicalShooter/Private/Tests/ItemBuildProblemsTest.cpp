// Mistakes in the data of an item are found and told (ItemUpgrades R33).

#include "Tests/ItemBuildSlotsFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ItemAbilities/ItemAttackAbility.h"
#include "ItemBuild/ItemBuildProblems.h"
#include "Loot/LootVarietyFragment.h"
#include "Misc/DataValidation.h"

namespace ItemBuildProblemsTest
{
	using namespace ItemBuildFixture;

	/** A base with a rule, a number and a port. */
	FItem MakeGun()
	{
		FItem Gun(TEXT("Weapon"), { GivingPort(EHexFace::Right, TEXT("Ammo"), TEXT("Damage")) });
		Gun.Build.Ability = UItemAttackAbility::StaticClass();
		Gun.Own(TEXT("Damage"), 10.f);
		Gun.Build.Rules.AddDefaulted_GetRef().Contribution.Changes.Add(Change(TEXT("Damage"), 1.f));
		return Gun;
	}

	/** An upgrade that gives damage while it has 100 power. */
	FItem MakeRockets()
	{
		FItem Rockets(TEXT("Ammo"), {});
		Rockets.Own(TEXT("Power"), 100.f);
		Rockets.Give(TEXT("Damage"), 5.f).Conditions.Add(AtLeast(TEXT("Power"), 100.f));
		return Rockets;
	}

	int32 Count(const FItem& Item)
	{
		return ItemBuildProblems::Find(Item.Build, FGameplayTagContainer(Role(TEXT("Weapon")))).Num();
	}

	/** Break makes exactly one mistake in Item. */
	void TestBroken(FAutomationTestBase& Test, const TCHAR* What, FItem Item, TFunctionRef<void(FItemBuild_ItemFragment&)> Break)
	{
		Break(Item.Build);
		Test.TestEqual(What, Count(Item), 1);
	}

	FInfo_ItemFragment MakeInfo()
	{
		FInfo_ItemFragment Info;
		Info.DisplayName = INVTEXT("Rockets");
		Info.Description = INVTEXT("Boom");
		Info.Icon = NewObject<UTexture2D>();
		return Info;
	}

	int32 CountInAsset(const FItem& Item, const FInfo_ItemFragment& Info, const FLootVariety_ItemFragment& Variety)
	{
		UItemDefinition* Asset = NewObject<UItemDefinition>();
		Asset->Manifest = Manifest(Item);
		Asset->Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FInfo_ItemFragment>(Info));
		Asset->Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FLootVariety_ItemFragment>(Variety));
		FDataValidationContext Context;
		const bool bInvalid = Asset->IsDataValid(Context) == EDataValidationResult::Invalid;
		return bInvalid == Context.GetNumErrors() > 0 ? static_cast<int32>(Context.GetNumErrors()) : INDEX_NONE;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildProblemsItemTest, "TypicalShooter.ItemBuild.Problems.OfTheItem", ItemBuildFixture::Flags)
bool FItemBuildProblemsItemTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildProblemsTest;
	TestEqual(TEXT("A good base"), Count(MakeGun()), 0);
	TestEqual(TEXT("A good upgrade"), Count(MakeRockets()), 0);
	TestBroken(*this, TEXT("A base without an ability"), MakeGun(), [](FItemBuild_ItemFragment& Build) { Build.Ability = nullptr; });
	TestBroken(*this, TEXT("An ability that never works: no slot for the item"), MakeRockets(),
		[](FItemBuild_ItemFragment& Build) { Build.Ability = UItemAttackAbility::StaticClass(); });
	TestBroken(*this, TEXT("No role"), MakeGun(), [](FItemBuild_ItemFragment& Build) { Build.Roles.Reset(); Build.Ability = nullptr; });
	TestBroken(*this, TEXT("An upgrade that gives nothing in its role"), MakeRockets(), [](FItemBuild_ItemFragment& Build) { Build.Contributions.Empty(); });
	TestBroken(*this, TEXT("The same number twice"), MakeGun(), [](FItemBuild_ItemFragment& Build) { Build.Properties.Add(FItemOwnProperty(Build.Properties[0])); });
	TestBroken(*this, TEXT("A number nobody described"), MakeGun(), [](FItemBuild_ItemFragment& Build) { Build.Properties.AddDefaulted(); });
	TestBroken(*this, TEXT("It needs power and can have none"), MakeGun(), [](FItemBuild_ItemFragment& Build)
	{
		Build.Properties.AddDefaulted_GetRef().Property = Property(TEXT("RequiredPower"));
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildProblemsGivenTest, "TypicalShooter.ItemBuild.Problems.OfWhatItGives", ItemBuildFixture::Flags)
bool FItemBuildProblemsGivenTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildProblemsTest;
	TestBroken(*this, TEXT("Given in a role the item has not"), MakeRockets(), [](FItemBuild_ItemFragment& Build) { Build.Contributions[0].Roles.AddTag(Role(TEXT("Power"))); });
	TestBroken(*this, TEXT("Given nowhere"), MakeRockets(), [](FItemBuild_ItemFragment& Build)
	{
		Build.Contributions.Add(FItemUpgradeContribution(Build.Contributions[0]));
		Build.Contributions[1].Roles.Reset();
	});
	TestBroken(*this, TEXT("A condition on a number the item has not"), MakeRockets(), [](FItemBuild_ItemFragment& Build) { Build.Contributions[0].Conditions[0].Property = Property(TEXT("Cooling")); });
	TestBroken(*this, TEXT("A change of a number nobody described"), MakeRockets(), [](FItemBuild_ItemFragment& Build) { Build.Contributions[0].Changes[0].Property = FGameplayTag(); });
	TestBroken(*this, TEXT("A contribution of nothing"), MakeRockets(), [](FItemBuild_ItemFragment& Build) { Build.Contributions[0].Changes.Empty(); });
	TestBroken(*this, TEXT("A trait added and removed"), MakeRockets(), [](FItemBuild_ItemFragment& Build)
	{
		Build.Contributions[0].Traits.Added.AddTag(Trait(TEXT("Piercing")));
		Build.Contributions[0].Traits.Removed.AddTag(Trait(TEXT("Piercing")));
	});
	TestBroken(*this, TEXT("A rule that changes a number the item has not"), MakeGun(), [](FItemBuild_ItemFragment& Build) { Build.Rules[0].Contribution.Changes[0].Property = Property(TEXT("Cooling")); });
	TestBroken(*this, TEXT("A rule that counts a number the item has not"), MakeGun(), [](FItemBuild_ItemFragment& Build) { Build.Rules[0].PerProperty = Property(TEXT("Power")); });
	TestBroken(*this, TEXT("A rule without a step"), MakeGun(), [](FItemBuild_ItemFragment& Build)
	{
		Build.Rules[0].PerProperty = Property(TEXT("Damage"));
		Build.Rules[0].Step = 0.f;
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildProblemsPortsTest, "TypicalShooter.ItemBuild.Problems.OfThePorts", ItemBuildFixture::Flags)
bool FItemBuildProblemsPortsTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildProblemsTest;
	TestBroken(*this, TEXT("Two ports on a face"), MakeGun(), [](FItemBuild_ItemFragment& Build) { Build.Ports.Add(Port(EHexFace::Right, TEXT("Power"))); });
	TestBroken(*this, TEXT("A port for nothing"), MakeGun(), [](FItemBuild_ItemFragment& Build) { Build.Ports[0].Role = FGameplayTag(); });
	TestBroken(*this, TEXT("A port for a role and a resource"), MakeGun(), [](FItemBuild_ItemFragment& Build) { Build.Ports[0].Resource = FGameplayTag::RequestGameplayTag(TEXT("Item.Kind.Soul")); });
	TestBroken(*this, TEXT("A port gives a number the item has not"), MakeGun(), [](FItemBuild_ItemFragment& Build) { Build.Ports[0].Gives.AddTag(Property(TEXT("Cooling"))); });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildProblemsAssetTest, "TypicalShooter.ItemBuild.Problems.ToldByTheAsset", ItemBuildFixture::Flags)
bool FItemBuildProblemsAssetTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildProblemsTest;
	const FLootVariety_ItemFragment Same;
	TestEqual(TEXT("A good item"), CountInAsset(MakeRockets(), MakeInfo(), Same), 0);
	FItem Broken = MakeRockets();
	Broken.Build.Roles.Reset();
	TestTrue(TEXT("The build's problems"), CountInAsset(Broken, MakeInfo(), Same) > 0);
	TestEqual(TEXT("No name, description and icon"), CountInAsset(MakeRockets(), FInfo_ItemFragment(), Same), 3);

	FLootVariety_ItemFragment Variety;
	Variety.Numbers.AddDefaulted_GetRef().Property = Property(TEXT("Damage"));
	Variety.PortLayouts.AddDefaulted_GetRef().Ports = { Port(EHexFace::Left, TEXT("Power")) };
	TestEqual(TEXT("A number it gives may vary"), CountInAsset(MakeRockets(), MakeInfo(), Variety), 0);
	Variety.Numbers[0].Property = Property(TEXT("Cooling"));
	TestEqual(TEXT("A number it does not have may not"), CountInAsset(MakeRockets(), MakeInfo(), Variety), 1);
	Variety.Numbers[0].Property = Property(TEXT("Damage"));
	Variety.Numbers[0].Share = FLootFloatRange(0.f, 1.f);
	TestEqual(TEXT("... nor be lost"), CountInAsset(MakeRockets(), MakeInfo(), Variety), 1);
	Variety.Numbers.Empty();
	Variety.PortLayouts[0].Ports.Add(Port(EHexFace::Left, TEXT("Ammo")));
	TestEqual(TEXT("The ports to pick from are checked too"), CountInAsset(MakeRockets(), MakeInfo(), Variety), 1);
	Variety.PortLayouts.Empty();
	Variety.Modifiers.AddDefaulted();
	TestEqual(TEXT("An empty modifier"), CountInAsset(MakeRockets(), MakeInfo(), Variety), 1);
	return true;
}

#endif
