// Time to kill of the balance lab (BalanceLab R6, R8): the shot times are checked against the game's weapon in a bare world.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BalanceLab/BalanceEnemy.h"
#include "BalanceLab/BalanceKill.h"
#include "BalanceLab/BalanceSetup.h"
#include "BalanceLab/BalanceWeaponClock.h"
#include "Grenade/GrenadeStats.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/PowerGridTestFixture.h"
#include "Tests/ReceiverTestParams.h"
#include "Tests/TestEnemies.h"

namespace BalanceLabKillTimeTest
{
	struct FFireMode
	{
		const TCHAR* Name = TEXT("");
		int32 Burst = 1;
		float ShotInterval = 0.f;
		float BurstInterval = 0.f;
		int32 Magazine = 1;
		float Reload = 0.f;
	};

	/** An endless and a charged source feeding a weapon. */
	TArray<FBalanceSetupItem> Setup(const FFireMode& Mode)
	{
		TArray<FBalanceSetupItem> Items;
		Items.AddDefaulted(3);
		Items[0].Manifest = PowerGridTest::Manifest(EPowerItemType::Source);
		Items[1].Manifest = PowerGridTest::Manifest(EPowerItemType::Source);
		Items[1].Manifest.Fragments[0].GetMutable<FPowerGrid_ItemFragment>().Source.Capacity = 100;
		Items[1].Location = FHhAxialCoord(1, -1);
		Items[2].Manifest = PowerGridTest::Manifest(EPowerItemType::Receiver, {
			{ EAttackAttribute::ShotsPerBurst, static_cast<float>(Mode.Burst) }, { EAttackAttribute::ShotInterval, Mode.ShotInterval },
			{ EAttackAttribute::BurstInterval, Mode.BurstInterval }, { EAttackAttribute::DamagePhysical, 10.f } });
		FPowerReceiverParams& Receiver = Items[2].Manifest.Fragments[0].GetMutable<FPowerGrid_ItemFragment>().Receiver;
		Receiver.MagazineSize = Mode.Magazine;
		Receiver.ReloadTime = Mode.Reload;
		Items[2].Location = ReceiverSlots::GetLocation(EReceiverSlot::Weapon);
		return Items;
	}

	struct FFired
	{
		/** Since the first shot. */
		TArray<float> Times;
		int32 ChargesSpent = 0;
	};

	/** The game's weapon fired for Seconds, the trigger pressed again as soon as it stops. */
	FFired FireInGame(const TArray<FBalanceSetupItem>& Items, const float Seconds, const float Step)
	{
		const ShootingTest::FWorldFixture F(true);
		const PowerGridTest::FArmed Shooter(F);
		TArray<UInventoryItem*> Placed;
		for (const FBalanceSetupItem& Item : Items)
		{
			Placed.Add(Shooter.Inventory->AddItem(Item.Manifest, Item.Location));
		}
		Shooter.Character->FindComponentByClass<UReceiverChargeComponent>()->CompleteReloadsNow();
		const int32 ChargesBefore = Placed[1]->GetCharge();
		TArray<double> Times;
		F.World->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([&Times, World = F.World](const AActor* Spawned)
		{
			if (Spawned && Spawned->IsA<AShotProjectile>())
			{
				Times.Add(World->GetTimeSeconds());
			}
		}));
		for (float Elapsed = 0.f; Elapsed < Seconds; Elapsed += Step)
		{
			const FGameplayAbilitySpec* Spec = Shooter.FindSpec(EAttackInputID::PrimaryAttack);
			if (Spec && !Spec->IsActive())
			{
				Shooter.Asc->AbilityLocalInputPressed(static_cast<int32>(EAttackInputID::PrimaryAttack));
			}
			F.Tick(Step * 0.5f, Step);
		}
		FFired Fired;
		for (const double Time : Times)
		{
			Fired.Times.Add(static_cast<float>(Time - Times[0]));
		}
		Fired.ChargesSpent = ChargesBefore - Placed[1]->GetCharge();
		return Fired;
	}

	FBalanceWeapon Rifle(const int32 Magazine, const float Reload)
	{
		FBalanceWeapon Weapon;
		Weapon.Stats.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 10.f);
		Weapon.Stats.ShotsPerBurst = 1;
		Weapon.Stats.BurstInterval = 0.5f;
		Weapon.MagazineSize = Magazine;
		Weapon.ReloadTime = Reload;
		Weapon.NumChargedSources = 2;
		return Weapon;
	}

	FBalanceTimeToKill Time(const FBalanceWeapon& Weapon, const float CritChance = 0.f)
	{
		FBalanceEnemy Enemy;
		Enemy.Health = 60.f;
		FCharacterStatValues Bonuses;
		Bonuses.Add(ECharacterStat::CritChance, CritChance);
		return BalanceKill::GetTime(Weapon, Bonuses, Enemy, FBalanceShotHits::Make(Weapon, 1, 0)).Get(FBalanceTimeToKill());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabKillTimeMatchesWeaponTest, "TypicalShooter.BalanceLab.KillTime.MatchesWeapon", ShootingTest::Flags)
bool FBalanceLabKillTimeMatchesWeaponTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabKillTimeTest;
	const TArray<FFireMode> Modes = {
		{ TEXT("Single shots"), 1, 0.f, 0.15f, 6, 0.8f },
		{ TEXT("Magazine ends mid-burst"), 3, 0.05f, 0.3f, 5, 0.7f },
		{ TEXT("Reload shorter than the pause"), 2, 0.05f, 0.4f, 4, 0.1f },
		{ TEXT("Shots of a burst at once"), 3, 0.f, 0.25f, 6, 0.5f } };
	for (const FFireMode& Mode : Modes)
	{
		const TArray<FBalanceSetupItem> Items = Setup(Mode);
		const FBalanceSetupStats Stats = BalanceSetup::Resolve(Items);
		// Fine steps: the game's timers fire on the first frame after their time.
		const FFired Fired = FireInGame(Items, 3.f, 0.001f);
		if (!TestTrue(*FString::Printf(TEXT("%s: the weapon works and fired"), Mode.Name), Stats.Weapon.IsSet() && Fired.Times.Num() > Mode.Magazine))
		{
			continue;
		}
		TestEqual(*FString::Printf(TEXT("%s: only the charged source pays"), Mode.Name), Stats.Weapon->NumChargedSources, 1);
		TestEqual(*FString::Printf(TEXT("%s: charges paid"), Mode.Name), Fired.ChargesSpent, Fired.Times.Num() / Mode.Magazine);
		FBalanceWeaponClock Clock(*Stats.Weapon);
		for (int32 Shot = 0; Shot < Fired.Times.Num(); ++Shot)
		{
			TestEqual(*FString::Printf(TEXT("%s: time of shot %d"), Mode.Name, Shot + 1), Clock.Fire(), Fired.Times[Shot], 0.03f);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabKillTimeReloadsTest, "TypicalShooter.BalanceLab.KillTime.Reloads", ShootingTest::Flags)
bool FBalanceLabKillTimeReloadsTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabKillTimeTest;
	TestEqual(TEXT("6 shots, 0.5 s apart"), Time(Rifle(30, 2.f)).WithoutCrits, 2.5f, 0.001f);
	const FBalanceTimeToKill Reloaded = Time(Rifle(4, 2.f));
	TestEqual(TEXT("A reload after the 4th shot: 1.5 + 2 + 0.5"), Reloaded.WithoutCrits, 4.f, 0.001f);
	TestEqual(TEXT("Magazines"), Reloaded.Magazines, 1.5f, 0.001f);
	TestEqual(TEXT("Charges: two sources pay for each"), Reloaded.SourceCharges, 3.f, 0.001f);
	TestEqual(TEXT("The last round kills: no reload"), Time(Rifle(6, 2.f)).WithoutCrits, 2.5f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabKillTimeCritsTest, "TypicalShooter.BalanceLab.KillTime.Crits", ShootingTest::Flags)
bool FBalanceLabKillTimeCritsTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabKillTimeTest;
	const FBalanceTimeToKill Always = Time(Rifle(30, 2.f), 100.f);
	TestEqual(TEXT("Always crits: 4 shots"), Always.Average, 1.5f, 0.001f);
	TestEqual(TEXT("... without them still 6"), Always.WithoutCrits, 2.5f, 0.001f);
	// 5.125 shots on average (see BalanceLab.Kill.Crits), 0.5 s apart.
	const FBalanceTimeToKill Half = Time(Rifle(30, 2.f), 50.f);
	TestEqual(TEXT("Half crits: average"), Half.Average, 4.125f * 0.5f, 0.03f);
	TestEqual(TEXT("Half crits: the unlucky tenth"), Half.Worst10Percent, 2.5f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabKillTimeGrenadesTest, "TypicalShooter.BalanceLab.KillTime.Grenades", ShootingTest::Flags)
bool FBalanceLabKillTimeGrenadesTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	const FBalanceEnemy Predicted = BalanceEnemies::Resolve(ATestEnemy::StaticClass(), 1);
	FGrenadeParams Grenade = ReceiverTestParams::Grenade();
	Grenade.Damage = FShotDamage();
	TestFalse(TEXT("No damage never kills"), BalanceKill::GetGrenades(Grenade, {}, Predicted).IsSet());
	Grenade.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 25.f);
	for (const float Bonus : { 0.f, 50.f })
	{
		FCharacterStatValues Bonuses;
		Bonuses.Add(ECharacterStat::GrenadeDamage, Bonus);
		const FGrenadeSnapshot Snapshot = GrenadeStats::MakeSnapshot(Grenade, Bonuses, 1.f);
		const AEnemyCharacter* Enemy = EnemiesTest::SpawnEnemy(F);
		int32 Thrown = 0;
		while (Enemy->GetHealth()->GetHealth() > 0.f && Thrown < 100)
		{
			FGrenadeExplosionContext Context{ F.World, Enemy->GetActorLocation(), Snapshot };
			Snapshot.Explosion.Get().Explode(Context);
			++Thrown;
		}
		TestEqual(*FString::Printf(TEXT("Grenades with +%.0f%% damage"), Bonus), BalanceKill::GetGrenades(Grenade, Bonuses, Predicted).Get(0), Thrown);
		const_cast<AEnemyCharacter*>(Enemy)->Destroy();
	}
	return true;
}

#endif
