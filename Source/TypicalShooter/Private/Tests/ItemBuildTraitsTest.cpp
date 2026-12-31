// Damage tags of a build (ItemUpgrades R11, R14): items add and remove them, a removed one wins. No world.

#include "Tests/ItemBuildTestFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Shooting/ShootingTags.h"

namespace ItemBuildTraitsTest
{
	using namespace ItemBuildFixture;

	FItem MakeUpgrade(const FGameplayTag& Added, const FGameplayTag& Removed)
	{
		FItem Upgrade(TEXT("Power"), {});
		FItemUpgradeContribution& Given = Upgrade.Build.Contributions.AddDefaulted_GetRef();
		Given.Roles = Upgrade.Build.Roles;
		if (Added.IsValid())
		{
			Given.Traits.AddTag(Added);
		}
		if (Removed.IsValid())
		{
			Given.Traits.RemoveTag(Removed);
		}
		return Upgrade;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildTraitsTest, "TypicalShooter.ItemBuild.Solver.TraitsAddedAndRemoved", ItemBuildFixture::Flags)
bool FItemBuildTraitsTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildTraitsTest;
	using namespace ShootingTags;
	FItem Gun(TEXT("Weapon"), { Port(EHexFace::Right, TEXT("Power")), Port(EHexFace::Left, TEXT("Power")) });
	Gun.Build.Traits.AddTag(Damage_Trait_Piercing);
	const FItem Glue = MakeUpgrade(Damage_Trait_Sticky, Damage_Trait_Piercing);
	const FItem Drill = MakeUpgrade(Damage_Trait_Piercing, FGameplayTag());
	const FItem Plain = MakeUpgrade(FGameplayTag(), Damage_Trait);

	const FItemBuildValues Glued = SolveFrom({ Gun.At(0, 0), Glue.At(1, 0) })[0];
	TestTrue(TEXT("Added"), Glued.HasTrait(Damage_Trait_Sticky));
	TestFalse(TEXT("... and removed"), Glued.HasTrait(Damage_Trait_Piercing));
	TestFalse(TEXT("Removed wins over another item's added one"),
		SolveFrom({ Gun.At(0, 0), Glue.At(1, 0), Drill.At(-1, 0) })[0].HasTrait(Damage_Trait_Piercing));
	TestTrue(TEXT("The parent tag removes all of them"),
		SolveFrom({ Gun.At(0, 0), Glue.At(1, 0), Plain.At(-1, 0) })[0].Traits.IsEmpty());
	return true;
}

#endif
