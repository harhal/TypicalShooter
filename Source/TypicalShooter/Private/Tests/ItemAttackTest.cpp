// The attack of a weapon item: numbers of its build, heat, the jam (ItemUpgrades R15-R19).

#include "Tests/ItemAttackFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ItemAbilities/ItemAttackStats.h"
#include "Shooting/ShootingSettings.h"
#include "Shooting/ShootingTags.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemAttackStatsTest, "TypicalShooter.Weapons.Attack.NumbersOfTheBuild", ItemBuildFixture::Flags)
bool FItemAttackStatsTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildFixture;
	FItemBuildValues Values;
	Values.Properties.Add(Property(TEXT("Damage")), 10.f);
	Values.Properties.Add(Property(TEXT("Damage.Acid")), 3.f);
	Values.Properties.Add(Property(TEXT("ShotsPerBurst")), 4.f);
	Values.Properties.Add(Property(TEXT("DamageLoss")), 0.25f);
	FAttackStats Stats = ItemAttackStats::Resolve(Values);
	TestEqual(TEXT("Plain damage is physical"), Stats.Damage.Get(ShootingTags::Damage_Type_Physical), 10.f);
	TestEqual(TEXT("... others have their own property"), Stats.Damage.Get(ShootingTags::Damage_Type_Acid), 3.f);
	TestEqual(TEXT("Shots of a burst"), Stats.ShotsPerBurst, 4);
	TestEqual(TEXT("What the item does not say is the attack's default"), Stats.PatternScale, GetDefault<UShootingSettings>()->AttackDefaults.FindRef(EAttackAttribute::PatternScale));
	TestFalse(TEXT("No piercing"), Stats.Damage.HasTrait(ShootingTags::Damage_Trait_Piercing));

	Values.Traits.AddTag(Trait(TEXT("Piercing")));
	Stats = ItemAttackStats::Resolve(Values);
	TestTrue(TEXT("The damage has the tags of the build"), Stats.Damage.HasTrait(ShootingTags::Damage_Trait_Piercing));
	TestTrue(TEXT("... the explosion too"), ItemAttackStats::ResolveExplosion(Values, {}).Damage.HasTrait(ShootingTags::Damage_Trait_Piercing));
	TestEqual(TEXT("... which loses the item's share"), Stats.DamageLoss, 0.25f);
	Values.Properties.Remove(Property(TEXT("DamageLoss")));
	TestEqual(TEXT("... or none"), ItemAttackStats::Resolve(Values).DamageLoss, 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemAttackPropertiesTest, "TypicalShooter.Weapons.Attack.EveryParameterHasAProperty", ItemBuildFixture::Flags)
bool FItemAttackPropertiesTest::RunTest(const FString& Parameters)
{
	const TMap<EAttackAttribute, FGameplayTag>& Properties = GetDefault<UShootingSettings>()->ItemProperties;
	TSet<FGameplayTag> Used;
	for (int32 Index = 0; Index < static_cast<int32>(EAttackAttribute::Count); ++Index)
	{
		const EAttackAttribute Attribute = static_cast<EAttackAttribute>(Index);
		const FGameplayTag Property = Properties.FindRef(Attribute);
		const FString Name = UEnum::GetValueAsString(Attribute);
		TestNotNull(Name + TEXT(" has a described property"), GetDefault<UItemBuildSettings>()->FindProperty(Property));
		TestFalse(Name + TEXT(" shares it with no other"), Used.Contains(Property));
		Used.Add(Property);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemAttackShotTest, "TypicalShooter.Weapons.Attack.ShotHitsAndHeats", ItemBuildFixture::Flags)
bool FItemAttackShotTest::RunTest(const FString& Parameters)
{
	using namespace ItemAttackTest;
	const FAttackFixture F(MakeGun());
	TestTrue(TEXT("Fires"), F.Pull());
	F.Tick(0.3f);
	TestEqual(TEXT("The damage of the item"), F.Lost(), 10.f);
	TestEqual(TEXT("A shot heats the slot"), F.Heat->GetHeat(F.WeaponSlot), 40.f);
	TestFalse(TEXT("Released, it stops"), F.IsFiring());

	F.Put(MakeAmplifier(), 1, 0);
	F.Pull();
	F.Tick(0.3f);
	TestEqual(TEXT("The next shot has the upgrade in it"), F.Lost(), 25.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemAttackPowerTest, "TypicalShooter.Weapons.Attack.RequiredPower", ItemBuildFixture::Flags)
bool FItemAttackPowerTest::RunTest(const FString& Parameters)
{
	using namespace ItemAttackTest;
	FItem Hungry = MakeGun();
	Hungry.Own(TEXT("Power"), 60.f);
	Hungry.Own(TEXT("RequiredPower"), 100.f);
	FItem Battery(TEXT("Power"), {});
	Battery.Give(TEXT("Power"), 40.f);
	const FAttackFixture F(Hungry);
	TestFalse(TEXT("Without enough power it does not fire"), F.Pull());
	F.Tick(0.3f);
	TestTrue(TEXT("... hits nothing and heats nothing"), F.Lost() == 0.f && F.Heat->GetHeat(F.WeaponSlot) == 0.f);

	UInventoryItem* Placed = F.Put(Battery, 1, 0);
	TestTrue(TEXT("Exactly enough is enough"), F.Pull(true));
	F.Tick(0.05f);
	F.Inventory->DestroyItem(Placed);
	F.Tick(1.f);
	TestFalse(TEXT("The battery taken away stops the burst"), F.IsFiring());
	TestEqual(TEXT("... after the shot it fed"), F.Lost(), 10.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemAttackJamTest, "TypicalShooter.Weapons.Attack.JamStopsIt", ItemBuildFixture::Flags)
bool FItemAttackJamTest::RunTest(const FString& Parameters)
{
	using namespace ItemAttackTest;
	const FAttackFixture F(MakeGun());
	F.Pull(true);
	F.Tick(1.f);
	TestEqual(TEXT("Held, it fires until the limit: the shot that reaches it is the last"), F.Lost(), 30.f);
	TestFalse(TEXT("Then it stops"), F.IsFiring());
	TestFalse(TEXT("Jammed, it does not start"), F.Pull());

	FItem Radiator(TEXT("Power"), {});
	Radiator.Give(TEXT("Cooling"), 1000.f);
	F.Put(Radiator, 1, 0);
	F.Tick(0.2f);
	TestTrue(TEXT("Cold, it fires again"), F.Pull());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemAttackProjectileTest, "TypicalShooter.Weapons.Attack.UpgradeReplacesTheProjectile", ItemBuildFixture::Flags)
bool FItemAttackProjectileTest::RunTest(const FString& Parameters)
{
	using namespace ItemAttackTest;
	const FAttackFixture F(MakeGun());
	const auto CountRockets = [&F]
	{
		int32 Count = 0;
		for (TActorIterator<ATestRocket> It(F.World); It; ++It)
		{
			++Count;
		}
		return Count;
	};
	F.Pull();
	TestEqual(TEXT("Its own projectile"), CountRockets(), 0);
	F.Tick(0.3f);

	FItem Rockets(TEXT("Power"), {});
	Rockets.GiveProjectile(ATestRocket::StaticClass());
	F.Put(Rockets, 1, 0);
	F.Pull();
	TestEqual(TEXT("The upgrade's"), CountRockets(), 1);
	F.Tick(0.3f);
	TestEqual(TEXT("... with the weapon's damage"), F.Lost(), 20.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemAttackRemovedTest, "TypicalShooter.Weapons.Attack.StopsOutsideItsSlot", ItemBuildFixture::Flags)
bool FItemAttackRemovedTest::RunTest(const FString& Parameters)
{
	using namespace ItemAttackTest;
	const FAttackFixture F(MakeGun());
	F.Pull(true);
	F.Inventory->MoveItem(F.Gun, FHhAxialCoord(0, 2));
	F.Tick(1.f);
	TestEqual(TEXT("Only the shot fired before"), F.Lost(), 10.f);
	TestFalse(TEXT("It stopped"), F.IsFiring());
	TestFalse(TEXT("... and does not start"), F.Pull());
	return true;
}

#endif
