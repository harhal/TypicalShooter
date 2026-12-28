// The balance lab's shield of the shield slot takes hits like the game's (BalanceLab R11, ItemUpgrades R23, R30).

#include "Tests/BalanceLabPresetItems.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BalanceLab/BalanceDefence.h"
#include "BalanceLab/BalanceSetup.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabItemShieldTest, "TypicalShooter.BalanceLab.ItemShield.TakesHitsLikeTheGame", ItemBuildFixture::Flags)
bool FBalanceLabItemShieldTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildFixture;
	const FItem Shield = MakeShield(50.f);
	const FShieldFixture F;
	F.PutShield(Shield);
	const FBalancePresetItem Item = BalanceLabTest::ShieldItem(Shield);
	const FBalanceSetupStats Setup = BalanceSetup::Resolve({ FBalanceSetupItem{ Item.Manifest, Item.Location } });
	TestEqual(TEXT("The setup has the shield's armor"), Setup.Bonuses.Get(ECharacterStat::Armor), F.Armor());
	FBalanceDefence Defence(Setup, true);
	FShotDamage Hit;
	Hit.Amounts.Add(ShootingTags::Damage_Type_Physical, 30.f);
	int32 Stopped = 0;
	int32 Passed = 0;
	constexpr float Step = 0.7f;
	for (int32 Index = 0; Index < 40; ++Index)
	{
		const float Lost = F.Hit(30.f);
		TestEqual(*FString::Printf(TEXT("Health lost to hit %d"), Index), Defence.TakeHit(Index * Step, Hit), Lost, 0.01f);
		++(Lost > 0.f ? Passed : Stopped);
		F.Wait(Step);
	}
	TestTrue(TEXT("The shield overheated and cooled down"), Stopped > 5 && Passed > 5);

	FBalanceDefence Bare(Setup, false);
	TestEqual(TEXT("Switched off: only the armor"), Bare.TakeHit(0.f, Hit), 20.f, 0.01f);
	return true;
}

#endif
