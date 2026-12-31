// What a base gives its upgrades: its port says, not the upgrade (ItemUpgrades R47).

#include "Tests/ItemBuildTestFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace ItemBuildPortGivesTest
{
	using namespace ItemBuildFixture;

	float PowerOfUpgrade(const FItemPort& Port, const FItem& Upgrade, const FItemSupply& Supply = FItemSupply())
	{
		FItem Gun(TEXT("Weapon"), { Port });
		Gun.Own(TEXT("Power"), 100.f);
		const TArray<FItemBuildValues> Values = SolveFrom({ Gun.At(0, 0), Upgrade.At(1, 0) }, Supply);
		return Values.IsValidIndex(1) ? Values[1].Get(Property(TEXT("Power"))) : -1.f;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPortGivesTest, "TypicalShooter.ItemBuild.PortGives.OnlyWhatItNames", ItemBuildFixture::Flags)
bool FPortGivesTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildPortGivesTest;
	FItem Rockets(TEXT("Ammo"), {});
	Rockets.Own(TEXT("Power"), 10.f);
	TestEqual(TEXT("An ordinary port gives nothing"), PowerOfUpgrade(Port(EHexFace::Right, TEXT("Ammo")), Rockets), 10.f);
	TestEqual(TEXT("A port that gives power adds the base's"), PowerOfUpgrade(GivingPort(EHexFace::Right, TEXT("Ammo"), TEXT("Power")), Rockets), 110.f);
	TestEqual(TEXT("... with what the slot gives the base"),
		PowerOfUpgrade(GivingPort(EHexFace::Right, TEXT("Ammo"), TEXT("Power")), Rockets, { Property(TEXT("Power")), 50.f }), 160.f);
	TestEqual(TEXT("A port that gives something else does not"), PowerOfUpgrade(GivingPort(EHexFace::Right, TEXT("Ammo"), TEXT("Damage")), Rockets), 10.f);
	const FItem Plain(TEXT("Ammo"), {});
	TestEqual(TEXT("An upgrade that knows no power gets none"), PowerOfUpgrade(GivingPort(EHexFace::Right, TEXT("Ammo"), TEXT("Power")), Plain), 0.f);
	return true;
}

#endif
