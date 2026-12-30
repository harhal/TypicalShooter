// Final numbers and traits of a build: the design's gauss example, percents, limits, order (ItemUpgrades R10-R14). No world.

#include "Tests/ItemBuildTestFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/ItemBuildGaussFixture.h"

namespace ItemBuildSolverTest
{
	using namespace ItemBuildFixture;

	void TestGun(FAutomationTestBase& Test, const TCHAR* What, const FItemBuildValues& Gun, const float Explosion, const float Heat, const bool bPiercing)
	{
		Test.TestEqual(FString::Printf(TEXT("%s: damage of the hit"), What), Gun.Get(Property(TEXT("Damage"))), 10.f);
		Test.TestEqual(FString::Printf(TEXT("%s: explosion"), What), Gun.Get(Property(TEXT("ExplosionDamage"))), Explosion);
		Test.TestEqual(FString::Printf(TEXT("%s: heat per shot"), What), Gun.Get(Property(TEXT("HeatPerShot"))), Heat);
		Test.TestEqual(FString::Printf(TEXT("%s: piercing"), What), Gun.HasTrait(Trait(TEXT("Piercing"))), bPiercing);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildSolverGaussTest, "TypicalShooter.ItemBuild.Solver.GaussExample", ItemBuildFixture::Flags)
bool FItemBuildSolverGaussTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildSolverTest;
	const FGaussItems G;
	{
		const TArray<FItemBuildValues> Full = SolveFrom({ G.Gauss.At(0, 0), G.Battery.At(0, -1), G.Radiator.At(-1, 1), G.Rockets.At(1, 0) });
		if (!TestEqual(TEXT("The gun and three upgrades"), Full.Num(), 4))
		{
			return false;
		}
		TestGun(*this, TEXT("Battery and rockets"), Full[0], 100.f, 20.f, false);
		TestEqual(TEXT("The gun's power is its own and the battery's"), Full[0].Get(Property(TEXT("Power"))), 200.f);
		TestEqual(TEXT("The radiator cools"), Full[0].Get(Property(TEXT("Cooling"))), 30.f);
		TestEqual(TEXT("The rockets add their own power to the gun's"), Full[1].Get(Property(TEXT("Power"))), 300.f);
	}
	{
		const TArray<FItemBuildValues> Weak = SolveFrom({ G.Gauss.At(0, 0), G.Rockets.At(1, 0) });
		TestGun(*this, TEXT("Rockets short of power change nothing"), Weak[0], 0.f, 10.f, true);
	}
	{
		const TArray<FItemBuildValues> Fed = SolveFrom({ G.Gauss.At(0, 0), G.Rockets.At(1, 0), G.Battery.At(2, 0) });
		TestGun(*this, TEXT("The battery at the rockets' own port feeds them as well"), Fed[0], 100.f, 20.f, false);
		TestEqual(TEXT("... but not the gun"), Fed[0].Get(Property(TEXT("Power"))), 100.f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildSolverPercentTest, "TypicalShooter.ItemBuild.Solver.SharesAndLimits", ItemBuildFixture::Flags)
bool FItemBuildSolverPercentTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildSolverTest;
	FItem Gun(nullptr, { Port(EHexFace::Right, TEXT("Power")), Port(EHexFace::Left, TEXT("Power")) });
	Gun.Own(TEXT("Damage"), 10.f);
	FItem Plus(TEXT("Power"), {});
	Plus.Give(TEXT("Damage"), 10.f);
	Plus.Give(TEXT("Damage"), 0.25f, EItemContributionKind::Share);
	Plus.Give(TEXT("Cooling"), 5.f);
	const TArray<FItemBuildValues> Values = SolveFrom({ Gun.At(0, 0), Plus.At(1, 0), Plus.At(-1, 0) });
	TestEqual(TEXT("(10 + 10 + 10) x (1 + 25 % + 25 %)"), Values[0].Get(Property(TEXT("Damage"))), 45.f);
	TestFalse(TEXT("A number the base has not is ignored"), Values[0].Properties.Contains(Property(TEXT("Cooling"))));

	FItem Drain(TEXT("Power"), {});
	Drain.Give(TEXT("Damage"), -100.f);
	TestEqual(TEXT("Not below the property's minimum"), SolveFrom({ Gun.At(0, 0), Drain.At(1, 0) })[0].Get(Property(TEXT("Damage"))), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildSolverRolesTest, "TypicalShooter.ItemBuild.Solver.ContributionsNameTheirRoles", ItemBuildFixture::Flags)
bool FItemBuildSolverRolesTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildSolverTest;
	FItem Gun(TEXT("Weapon"), { Port(EHexFace::Right, TEXT("Power")), Port(EHexFace::Left, TEXT("Radiator")) });
	Gun.Own(TEXT("Power"), 100.f);
	Gun.Own(TEXT("Cooling"), 15.f);
	FItem Cryocell(TEXT("Power"), {});
	Cryocell.Build.Roles.AddTag(Role(TEXT("Radiator")));
	Cryocell.Give(TEXT("Power"), 50.f).Roles = FGameplayTagContainer(Role(TEXT("Power")));
	Cryocell.Give(TEXT("Cooling"), 5.f);

	Cryocell.Give(TEXT("Power"), 1000.f).Roles.Reset();

	const FItemBuildValues AsPower = SolveFrom({ Gun.At(0, 0), Cryocell.At(1, 0) })[0];
	TestEqual(TEXT("At the power port: power, and nothing of a contribution without roles"), AsPower.Get(Property(TEXT("Power"))), 150.f);
	TestEqual(TEXT("... and what it gives in both roles"), AsPower.Get(Property(TEXT("Cooling"))), 20.f);
	const FItemBuildValues AsRadiator = SolveFrom({ Gun.At(0, 0), Cryocell.At(-1, 0) })[0];
	TestEqual(TEXT("At the radiator port: no power"), AsRadiator.Get(Property(TEXT("Power"))), 100.f);
	TestEqual(TEXT("... only the cooling"), AsRadiator.Get(Property(TEXT("Cooling"))), 20.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildSolverOrderTest, "TypicalShooter.ItemBuild.Solver.ConditionsDoNotChain", ItemBuildFixture::Flags)
bool FItemBuildSolverOrderTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildSolverTest;
	FItem Gun(nullptr, { Port(EHexFace::Right, TEXT("Power")), GivingPort(EHexFace::Left, TEXT("Ammo"), TEXT("Power")) });
	Gun.Own(TEXT("Power"), 100.f);
	Gun.Own(TEXT("Damage"), 10.f);
	// Gives power only under its own condition, which holds; the ammo needs that power.
	FItem Booster(TEXT("Power"), {});
	Booster.Own(TEXT("Power"), 1.f);
	Booster.Give(TEXT("Power"), 100.f).Conditions = { AtLeast(TEXT("Power"), 1.f) };
	FItem Ammo(TEXT("Ammo"), {});
	Ammo.Own(TEXT("Power"), 0.f);
	Ammo.Give(TEXT("Damage"), 50.f).Conditions = { AtLeast(TEXT("Power"), 200.f) };

	for (const TArray<FItemBuildPlacement>& Items : { TArray<FItemBuildPlacement>{ Gun.At(0, 0), Booster.At(1, 0), Ammo.At(-1, 0) },
		TArray<FItemBuildPlacement>{ Gun.At(0, 0), Ammo.At(-1, 0), Booster.At(1, 0) } })
	{
		const TArray<FItemBuildValues> Values = SolveFrom(Items);
		TestEqual(TEXT("The conditional power arrives"), Values[0].Get(Property(TEXT("Power"))), 200.f);
		TestEqual(TEXT("... but turns no other condition on"), Values[0].Get(Property(TEXT("Damage"))), 10.f);
	}

	FItem Missing(TEXT("Ammo"), {});
	Missing.Give(TEXT("Damage"), 50.f).Conditions = { AtLeast(TEXT("Cooling"), 0.f) };
	TestEqual(TEXT("A condition on a number the item has not never holds"),
		SolveFrom({ Gun.At(0, 0), Missing.At(-1, 0) })[0].Get(Property(TEXT("Damage"))), 10.f);
	return true;
}

#endif
