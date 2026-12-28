// The base decides what an upgrade does to it: port rules and the base's own rules (ItemUpgrades R12, R13). No world.

#include "Tests/ItemBuildTestFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace ItemBuildBaseRulesTest
{
	using namespace ItemBuildFixture;

	FItemPortRule PortRule(const TCHAR* Name, const float Multiplier, const FGameplayTag& Target = FGameplayTag())
	{
		FItemPortRule Rule;
		Rule.Property = Property(Name);
		Rule.Multiplier = Multiplier;
		Rule.Target = Target;
		return Rule;
	}

	/** A gun with a battery port on the right that takes power by Rules. */
	FItem MakeGun(std::initializer_list<FItemPortRule> Rules)
	{
		FItemPort Taker = Port(EHexFace::Right, TEXT("Power"));
		Taker.Rules = Rules;
		FItem Gun(nullptr, { Taker });
		Gun.Own(TEXT("Power"), 100.f);
		Gun.Own(TEXT("Damage"), 10.f);
		return Gun;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildPortRulesTest, "TypicalShooter.ItemBuild.Solver.PortRules", ItemBuildFixture::Flags)
bool FItemBuildPortRulesTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildBaseRulesTest;
	FItem Battery(TEXT("Power"), {});
	Battery.Give(TEXT("Power"), 100.f);
	Battery.Give(TEXT("Damage"), 1.f);
	const auto Build = [&Battery](const FItem& Gun) { return SolveFrom({ Gun.At(0, 0), Battery.At(1, 0) })[0]; };

	const FItemBuildValues Refused = Build(MakeGun({ PortRule(TEXT("Power"), 0.f) }));
	TestEqual(TEXT("A property the port does not take"), Refused.Get(Property(TEXT("Power"))), 100.f);
	TestEqual(TEXT("... leaves the others alone"), Refused.Get(Property(TEXT("Damage"))), 11.f);

	TestEqual(TEXT("Taken by half"), Build(MakeGun({ PortRule(TEXT("Power"), 0.5f) })).Get(Property(TEXT("Power"))), 150.f);

	const FItemBuildValues Turned = Build(MakeGun({ PortRule(TEXT("Power"), 0.1f, Property(TEXT("Damage"))) }));
	TestEqual(TEXT("Turned into another property"), Turned.Get(Property(TEXT("Damage"))), 21.f);
	TestEqual(TEXT("... and not counted in its own"), Turned.Get(Property(TEXT("Power"))), 100.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildBaseRulesTest, "TypicalShooter.ItemBuild.Solver.BaseRules", ItemBuildFixture::Flags)
bool FItemBuildBaseRulesTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildBaseRulesTest;
	FItem Battery(TEXT("Power"), {});
	FItemContribution& Power = Battery.Give(TEXT("Power"), 250.f);

	// +5 damage for every 100 power over 100; piercing from 300 power.
	FItem Gun = MakeGun({});
	FItemBaseRule& PerPower = Gun.Build.Rules.AddDefaulted_GetRef();
	PerPower.Contribution.Changes = { Change(TEXT("Damage"), 5.f) };
	PerPower.PerProperty = Property(TEXT("Power"));
	PerPower.From = 100.f;
	PerPower.Step = 100.f;
	FItemBaseRule& Pierce = Gun.Build.Rules.AddDefaulted_GetRef();
	Pierce.Contribution.Conditions = { AtLeast(TEXT("Power"), 300.f) };
	Pierce.Contribution.AddedTraits.AddTag(Trait(TEXT("Piercing")));

	const FItemBuildValues Alone = SolveFrom({ Gun.At(0, 0) })[0];
	TestEqual(TEXT("Nothing over 100 power: no extra damage"), Alone.Get(Property(TEXT("Damage"))), 10.f);
	TestFalse(TEXT("... and no piercing"), Alone.HasTrait(Trait(TEXT("Piercing"))));

	const FItemBuildValues Fed = SolveFrom({ Gun.At(0, 0), Battery.At(1, 0) })[0];
	TestEqual(TEXT("350 power: two full steps"), Fed.Get(Property(TEXT("Damage"))), 20.f);
	TestTrue(TEXT("... and piercing"), Fed.HasTrait(Trait(TEXT("Piercing"))));

	Power.Changes[0].Value = -50.f;
	TestEqual(TEXT("Below From the rule takes nothing away"), SolveFrom({ Gun.At(0, 0), Battery.At(1, 0) })[0].Get(Property(TEXT("Damage"))), 10.f);
	return true;
}

#endif
