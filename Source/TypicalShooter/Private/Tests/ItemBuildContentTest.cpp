// The base and upgrade items of the game (ItemUpgrades R5a, R6a, R10, R11): their data makes sense, and the design's example
// works. Rules only, no exact numbers.

#include "Tests/ItemBuildTestFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/AssetRegistryModule.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/ItemBuildTags.h"
#include "Shooting/ShootingTags.h"
#include "Tests/ItemExampleContent.h"

namespace ItemBuildContentTest
{
	using namespace ItemBuildFixture;

	void CheckContribution(FAutomationTestBase& Test, const FString& Name, const FItemBuild_ItemFragment& Build, const FItemContribution& Given)
	{
		for (const FItemCondition& Condition : Given.Conditions)
		{
			Test.TestNotNull(Name + TEXT(": a condition is about a number of the item itself: ") + Condition.Property.ToString(), Build.FindProperty(Condition.Property));
		}
		for (const FItemPropertyChange& Change : Given.Changes)
		{
			Test.TestNotNull(Name + TEXT(": gives a described property"), GetDefault<UItemBuildSettings>()->FindProperty(Change.Property));
		}
		Test.TestFalse(Name + TEXT(": does not add and remove the same trait"), Given.Traits.Added.HasAnyExact(Given.Traits.Removed));
	}

	void CheckItem(FAutomationTestBase& Test, const FString& Name, const FItemBuild_ItemFragment& Build)
	{
		Test.TestFalse(Name + TEXT(" has a role"), Build.Roles.IsEmpty());
		for (const FItemUpgradeContribution& Given : Build.Contributions)
		{
			Test.TestTrue(Name + TEXT(": gives something only in roles it has"), !Given.Roles.IsEmpty() && Build.Roles.HasAllExact(Given.Roles));
			CheckContribution(Test, Name, Build, Given);
		}
		for (const FItemBaseRule& Rule : Build.Rules)
		{
			CheckContribution(Test, Name, Build, Rule.Contribution);
		}
		Test.TestTrue(Name + TEXT(": an item that needs power can have it"), !Build.FindProperty(ItemBuildTags::Item_Property_RequiredPower)
			|| Build.FindProperty(ItemBuildTags::Item_Property_Power));
		TSet<EHexFace> Faces;
		for (const FItemPort& Port : Build.Ports)
		{
			Test.TestTrue(Name + TEXT(": a port takes a role or a resource, not both"), Port.Role.IsValid() != Port.Resource.IsValid());
			for (const FGameplayTag& Given : Port.Gives)
			{
				Test.TestNotNull(Name + TEXT(": a port gives a number of the item itself: ") + Given.ToString(), Build.FindProperty(Given));
			}
			Test.TestFalse(Name + TEXT(": one port on a face"), Faces.Contains(Port.Face));
			Faces.Add(Port.Face);
		}
	}

	const FItemBuild_ItemFragment* LoadBuild(FAutomationTestBase& Test, const TCHAR* Name)
	{
		const UItemDefinition* Definition = ItemExampleContent::Load(Name);
		const FItemBuild_ItemFragment* Build = Definition ? Definition->Manifest.GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
		Test.TestNotNull(FString::Printf(TEXT("The game has the item %s"), Name), Build);
		return Build;
	}

	/** Upgrade beside the base at the face of the base's port for Role, turned so that its own port looks away. */
	FItemBuildPlacement At(const FItemBuild_ItemFragment& Base, const FItemBuild_ItemFragment& Upgrade, const TCHAR* RoleName)
	{
		const FItemPort* Port = Base.Ports.FindByPredicate([Wanted = Role(RoleName)](const FItemPort& Each) { return Each.Role == Wanted; });
		return { Port ? HexFaces::GetNeighbor(FHhAxialCoord(0, 0), Port->Face) : FHhAxialCoord(0, 0), 0, &Upgrade };
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildContentTest, "TypicalShooter.ItemBuild.Content.EveryItemMakesSense", ItemBuildFixture::Flags)
bool FItemBuildContentTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildContentTest;
	TArray<FAssetData> Assets;
	IAssetRegistry::GetChecked().GetAssetsByClass(UItemDefinition::StaticClass()->GetClassPathName(), Assets);
	int32 Upgrades = 0;
	for (const FAssetData& Asset : Assets)
	{
		const UItemDefinition* Definition = Cast<UItemDefinition>(Asset.GetAsset());
		if (const FItemBuild_ItemFragment* Build = Definition ? Definition->Manifest.GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr)
		{
			CheckItem(*this, Definition->GetName(), *Build);
			Upgrades += Build->Contributions.IsEmpty() ? 0 : 1;
		}
	}
	TestTrue(TEXT("The game has upgrades"), Upgrades > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildExampleTest, "TypicalShooter.ItemBuild.Content.GaussAndRockets", ItemBuildFixture::Flags)
bool FItemBuildExampleTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildContentTest;
	const FItemBuild_ItemFragment* Gauss = LoadBuild(*this, TEXT("Gauss"));
	const FItemBuild_ItemFragment* Cell = LoadBuild(*this, TEXT("PowerCell"));
	const FItemBuild_ItemFragment* Radiator = LoadBuild(*this, TEXT("Radiator"));
	const FItemBuild_ItemFragment* Rockets = LoadBuild(*this, TEXT("Rockets"));
	if (!Gauss || !Cell || !Radiator || !Rockets)
	{
		return false;
	}
	const UInventorySlotLayout* Layout = GetDefault<UItemBuildSettings>()->SlotLayout.LoadSynchronous();
	const FItemSupply Supply = Layout ? Layout->FindSlot(FHhAxialCoord(0, 0))->Supply.Get(0) : FItemSupply();
	const auto Solve = [Gauss, Supply](TArray<FItemBuildPlacement> Upgrades)
	{
		Upgrades.Insert({ FHhAxialCoord(0, 0), 0, Gauss }, 0);
		return SolveFrom(Upgrades, Supply)[0];
	};
	const FItemBuildPlacement CellAt = At(*Gauss, *Cell, TEXT("Power"));
	const FItemBuildPlacement RadiatorAt = At(*Gauss, *Radiator, TEXT("Radiator"));
	const FItemBuildPlacement RocketsAt = At(*Gauss, *Rockets, TEXT("Ammo"));
	const auto Explosion = [](const FItemBuildValues& Values) { return Values.Get(ItemBuildTags::Item_Property_ExplosionDamage); };
	const auto Heat = [](const FItemBuildValues& Values) { return Values.Get(ItemBuildTags::Item_Property_HeatPerShot); };
	const auto Pierces = [](const FItemBuildValues& Values) { return Values.HasTrait(ShootingTags::Damage_Trait_Piercing); };

	const FItemBuildValues Alone = Solve({});
	TestTrue(TEXT("The gauss alone pierces and does not explode"), Pierces(Alone) && Explosion(Alone) == 0.f);

	const FItemBuildValues Unfed = Solve({ RocketsAt });
	TestTrue(TEXT("Rockets without power change nothing"), Pierces(Unfed) && Explosion(Unfed) == 0.f && Heat(Unfed) == Heat(Alone));

	const FItemBuildValues Full = Solve({ CellAt, RadiatorAt, RocketsAt });
	TestTrue(TEXT("With the power cell they explode"), Explosion(Full) > 0.f && Full.Get(ItemBuildTags::Item_Property_ExplosionRadius) > 0.f);
	TestTrue(TEXT("... heat the weapon more"), Heat(Full) > Heat(Alone));
	TestFalse(TEXT("... and take the piercing away"), Pierces(Full));
	TestTrue(TEXT("The radiator cools"), Full.Get(ItemBuildTags::Item_Property_Cooling) > Alone.Get(ItemBuildTags::Item_Property_Cooling));
	return true;
}

#endif
