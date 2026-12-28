// The shield of an item in the shield slot (ItemUpgrades R23, R30): it stops hits by itself and heats up, overheated it lets them
// through until it is cold; it gives armor.

#include "Tests/ShieldItemFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ItemAbilities/ItemCurse.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShieldItemOverheatTest, "TypicalShooter.Shield.Item.StopsHitsUntilItOverheats", ItemBuildFixture::Flags)
bool FShieldItemOverheatTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildFixture;
	const FShieldFixture F;
	TestEqual(TEXT("An empty slot stops nothing"), F.Hit(40.f), 40.f);
	F.PutShield(MakeShield());
	TestEqual(TEXT("The shield stops a hit by itself"), F.Hit(40.f), 0.f);
	TestEqual(TEXT("... which heats its slot"), F.Heat->GetHeat(F.ShieldSlot), 40.f);
	TestEqual(TEXT("... and no weapon"), F.Heat->GetHeat(F.WeaponSlot), 0.f);
	F.Wait(1.f);
	TestEqual(TEXT("It cools between the hits: 30 of heat, 70 more to stop"), F.Hit(90.f), 20.f, 0.01f);
	TestTrue(TEXT("Overheated"), F.Heat->IsJammed(F.ShieldSlot));
	F.Wait(5.f);
	TestEqual(TEXT("Everything passes till it is cold"), F.Hit(30.f), 30.f);
	TestEqual(TEXT("... and does not heat it"), F.Heat->GetHeat(F.ShieldSlot), 50.f, 0.01f);
	F.Wait(5.1f);
	TestEqual(TEXT("Cold: it stops hits again"), F.Hit(30.f), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShieldItemUpgradeTest, "TypicalShooter.Shield.Item.UpgradesWork", ItemBuildFixture::Flags)
bool FShieldItemUpgradeTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildFixture;
	const FShieldFixture F;
	F.PutShield(MakeShield());
	FItem Radiator(TEXT("Radiator"), {});
	Radiator.Give(TEXT("Cooling"), 15.f);
	FItemCurse Curse;
	Curse.Curse = TInstancedStruct<FReceiverCurse>::Make<FTestShieldCurse>();
	Radiator.GiveBehavior(Curse);
	F.Put(Radiator, 4, 0);
	F.Hit(100.f);
	F.Wait(2.f);
	TestEqual(TEXT("A radiator cools the shield too"), F.Heat->GetHeat(F.ShieldSlot), 50.f, 0.01f);
	TestEqual(TEXT("A curse answers every stopped hit"), F.Actor->Tags.Num(), 1);
	F.Hit(10.f);
	TestEqual(TEXT("... and none that passes"), F.Actor->Tags.Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShieldItemArmorTest, "TypicalShooter.Shield.Item.GivesArmor", ItemBuildFixture::Flags)
bool FShieldItemArmorTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildFixture;
	const FShieldFixture F;
	TestEqual(TEXT("No shield, no armor"), F.Armor(), 0.f);
	UInventoryItem* Shield = F.PutShield(MakeShield(50.f));
	TestEqual(TEXT("The shield's armor"), F.Armor(), 50.f);
	FItem Plate(TEXT("Radiator"), {});
	Plate.Give(TEXT("Armor"), 50.f);
	F.Put(Plate, 4, 0);
	TestEqual(TEXT("An upgrade adds to it"), F.Armor(), 100.f);
	TestEqual(TEXT("Armor halves what passes the shield"), F.Hit(140.f), 20.f, 0.01f);
	TestEqual(TEXT("... and works while the shield is overheated"), F.Hit(40.f), 20.f, 0.01f);
	F.Inventory->DestroyItem(Shield);
	TestEqual(TEXT("Taken out: no armor"), F.Armor(), 0.f);
	return true;
}

#endif
