// A weapon's push and stun reach whom its shot hits (push and stun R14, R15, R21): its own and its upgrade's numbers, no more with a
// crit, less after every pierced target.

#include "Tests/ItemAttackFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/EnemyCharacter.h"
#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "ItemBuild/ItemBuildSettings.h"
#include "ItemBuild/ItemBuildTags.h"
#include "Push/PushableComponent.h"
#include "UI/ItemInfo/ItemInfoDisplay.h"

namespace PushWeaponTest
{
	using namespace ItemAttackTest;

	/** The gun that pushes with 300 and has room for stun. */
	FItem MakePushingGun()
	{
		FItem Gun = MakeGun();
		Gun.Own(TEXT("Push"), 300.f);
		Gun.Own(TEXT("Stun"), 0.f);
		return Gun;
	}

	FItem MakeStunAmmo()
	{
		FItem Ammo(TEXT("Power"), {});
		Ammo.Give(TEXT("Stun"), 200.f);
		return Ammo;
	}

	/** An enemy in the line of fire that Threshold of stun at once stuns; it takes any push. */
	AEnemyCharacter* SpawnTarget(const FAttackFixture& F, const double Distance, const float Threshold)
	{
		AEnemyCharacter* Enemy = F.World->SpawnActor<AEnemyCharacter>(FVector(Distance, 0.0, 0.0), FRotator::ZeroRotator);
		FPushableSettings& Settings = Enemy->GetPushable()->Settings;
		Settings.PushLimit = 10000.f;
		Settings.StunThreshold = Threshold;
		Settings.StunDuration = 1.f;
		return Enemy;
	}

	struct FShotAtEnemies : FAttackFixture
	{
		AEnemyCharacter* First = nullptr;
		AEnemyCharacter* Second = nullptr;

		FShotAtEnemies(const FItem& GunItem, const float FirstThreshold, const float SecondThreshold) : FAttackFixture(GunItem)
		{
			Dummy->Destroy();
			First = SpawnTarget(*this, 400.0, FirstThreshold);
			Second = SpawnTarget(*this, 700.0, SecondThreshold);
		}

		void Shoot() const
		{
			Pull();
			Tick(0.25f);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPushWeaponTest, "TypicalShooter.Push.WeaponAndAmmoCarryIt", ItemBuildFixture::Flags)
bool FPushWeaponTest::RunTest(const FString& Parameters)
{
	using namespace PushWeaponTest;
	for (const bool bAmmo : {false, true})
	{
		const FShotAtEnemies F(MakePushingGun(), 199.f, 1.f);
		if (bAmmo)
		{
			F.Put(MakeStunAmmo(), 1, 0);
		}
		F.Shoot();
		TestTrue(TEXT("The shot pushes along its flight"), F.First->GetActorLocation().X > 420.0);
		TestEqual(TEXT("... and stuns only with the ammo for it"), F.First->GetStagger()->IsStunned(), bAmmo);
		TestFalse(TEXT("It stops in its first target"), F.Second->GetStagger()->IsStunned());
	}
	const FShotAtEnemies Plain(MakeGun(), 1.f, 1.f);
	Plain.Put(MakeStunAmmo(), 1, 0);
	Plain.Shoot();
	TestTrue(TEXT("A weapon without the numbers neither pushes"), FMath::IsNearlyEqual(Plain.First->GetActorLocation().X, 400.0, 1.0));
	TestFalse(TEXT("... nor stuns, whatever its ammo gives"), Plain.First->GetStagger()->IsStunned());

	FItem Crits = MakePushingGun();
	Crits.Own(TEXT("CritChance"), 100.f);
	Crits.Own(TEXT("CritDamage"), 100.f);
	const FShotAtEnemies Crit(Crits, 201.f, 1.f);
	Crit.Put(MakeStunAmmo(), 1, 0);
	Crit.Shoot();
	TestFalse(TEXT("A crit does not multiply the stun"), Crit.First->GetStagger()->IsStunned());

	FItem Pierces = MakePushingGun();
	Pierces.Own(TEXT("DamageLoss"), 0.5f);
	Pierces.Build.Traits.AddTag(Trait(TEXT("Piercing")));
	for (const float Threshold : {99.f, 101.f})
	{
		const FShotAtEnemies F(Pierces, 199.f, Threshold);
		F.Put(MakeStunAmmo(), 1, 0);
		F.Shoot();
		TestTrue(TEXT("The first target takes all the stun"), F.First->GetStagger()->IsStunned());
		TestEqual(TEXT("... the second what is left of it, like of the damage"), F.Second->GetStagger()->IsStunned(), Threshold < 100.f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPushWeaponInfoTest, "TypicalShooter.Push.ShownInTheItemInfo", ItemBuildFixture::Flags)
bool FPushWeaponInfoTest::RunTest(const FString& Parameters)
{
	using namespace PushWeaponTest;
	const FAttackFixture F(MakePushingGun());
	F.Put(MakeStunAmmo(), 1, 0);
	const FItemInfoDisplay Shown = ItemInfoDisplay::Build(*F.Gun, F.Builds);
	for (const FGameplayTag& Tag : {ItemBuildTags::Item_Property_Push.GetTag(), ItemBuildTags::Item_Property_Stun.GetTag()})
	{
		const FItemPropertyInfo* Info = GetDefault<UItemBuildSettings>()->FindProperty(Tag);
		if (TestNotNull(Tag.ToString() + TEXT(" has a name"), Info))
		{
			TestTrue(Tag.ToString() + TEXT(" is shown"), Shown.Numbers.ContainsByPredicate([Info](const FItemInfoNumber& Each) { return Each.Name.EqualTo(Info->Name); }));
		}
	}
	for (const FGameplayTag& Tag : {ItemBuildTags::Item_Property_ExplosionPush.GetTag(), ItemBuildTags::Item_Property_ExplosionStun.GetTag()})
	{
		TestNotNull(Tag.ToString() + TEXT(" has a name"), GetDefault<UItemBuildSettings>()->FindProperty(Tag));
	}
	return true;
}

#endif
