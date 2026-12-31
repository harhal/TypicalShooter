// The balance lab fires an item weapon like the game does (BalanceLab R2, R6; ItemUpgrades R2a, R17-R19): the same build in a
// bare world and in the lab.

#include "Tests/ItemAbilityFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BalanceLab/BalanceEnemy.h"
#include "BalanceLab/BalanceItemWeapon.h"
#include "BalanceLab/BalanceKill.h"
#include "BalanceLab/BalanceLabSettings.h"
#include "BalanceLab/BalanceWeaponClock.h"
#include "ItemAbilities/SlotCoolingAbility.h"
#include "Shooting/ShotProjectile.h"
#include "TypicalShooterCharacter.h"

namespace BalanceLabItemWeaponTest
{
	using namespace ItemBuildFixture;

	struct FMode
	{
		const TCHAR* Name = TEXT("");
		float Burst = 1.f;
		float ShotInterval = 0.f;
		float BurstInterval = 0.f;
		float HeatPerShot = 0.f;
		float Cooling = 0.f;
		/** With the button held while it is jammed. */
		float ActiveCooling = 0.f;
	};

	FItem MakeGun(const FMode& Mode)
	{
		FItem Gun(TEXT("Weapon"), {});
		Gun.Own(TEXT("Damage"), 10.f);
		Gun.Own(TEXT("ShotsPerBurst"), Mode.Burst);
		Gun.Own(TEXT("ShotInterval"), Mode.ShotInterval);
		Gun.Own(TEXT("BurstInterval"), Mode.BurstInterval);
		Gun.Own(TEXT("HeatPerShot"), Mode.HeatPerShot);
		Gun.Own(TEXT("MaxHeat"), 100.f);
		Gun.Own(TEXT("Cooling"), Mode.Cooling);
		return Gun;
	}

	/** Shot times since the first one: the trigger is kept pressed, and pressed again as soon as the weapon can fire. */
	TArray<float> FireInGame(const FAbilityFixture& F, const float ActiveCooling, const float Seconds)
	{
		constexpr float Step = 0.001f; // the game's timers fire on the first frame after their time
		TArray<float> Times;
		F.World->SetBegunPlay(true);
		const FDelegateHandle Handle = F.World->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([&Times, &F](const AActor* Spawned)
		{
			if (Spawned && Spawned->IsA<AShotProjectile>())
			{
				Times.Add(static_cast<float>(F.World->GetTimeSeconds()));
			}
		}));
		const FGameplayAbilitySpecHandle Attack = F.Asc->GiveAbility(
			FGameplayAbilitySpec(UTestItemAttackAbility::StaticClass(), 1, INDEX_NONE, F.BaseOf(F.WeaponSlot)));
		for (float Elapsed = 0.f; Elapsed < Seconds; Elapsed += Step)
		{
			FGameplayAbilitySpec* Spec = F.Asc->FindAbilitySpecFromHandle(Attack);
			Spec->InputPressed = true;
			if (!Spec->IsActive())
			{
				F.Asc->TryActivateAbility(Attack);
			}
			const bool bJammed = F.Heat->IsJammed(F.WeaponSlot);
			if (bJammed != (F.Heat->GetActivelyCooledSlot() == F.WeaponSlot))
			{
				F.Heat->SetActiveCooling(bJammed ? F.WeaponSlot : INDEX_NONE, ActiveCooling);
			}
			++GFrameCounter;
			F.World->Tick(LEVELTICK_All, Step);
		}
		F.World->RemoveOnActorSpawnedHandler(Handle);
		F.World->SetBegunPlay(false);
		for (int32 Shot = Times.Num() - 1; Shot >= 0; --Shot)
		{
			Times[Shot] -= Times[0];
		}
		return Times;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabItemWeaponHeatTest, "TypicalShooter.BalanceLab.ItemWeapon.HeatMatchesWeapon", ItemBuildFixture::Flags)
bool FBalanceLabItemWeaponHeatTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabItemWeaponTest;
	const TArray<FMode> Modes = {
		{ TEXT("Single shots"), 1.f, 0.f, 0.15f, 30.f, 80.f },
		{ TEXT("Cooled with the button"), 1.f, 0.f, 0.15f, 30.f, 80.f, 120.f },
		{ TEXT("Only the button cools it"), 1.f, 0.f, 0.15f, 30.f, 0.f, 100.f },
		{ TEXT("Jams mid-burst"), 3.f, 0.05f, 0.3f, 21.f, 100.f },
		{ TEXT("Cools faster than it heats"), 2.f, 0.05f, 0.4f, 10.f, 200.f },
		{ TEXT("Jam shorter than the pause"), 1.f, 0.f, 0.4f, 100.f, 1000.f },
		{ TEXT("Shots of a burst at once"), 3.f, 0.f, 0.25f, 31.f, 200.f } };
	for (const FMode& Mode : Modes)
	{
		const FAbilityFixture F(MakeGun(Mode));
		const TArray<float> Times = FireInGame(F, Mode.ActiveCooling, 4.f);
		const FBalanceWeapon Weapon = BalanceItemWeapon::Make(*F.Builds->GetSlotBuild(F.WeaponSlot)->GetValues(), *GetDefault<UTestItemAttackAbility>(), Mode.ActiveCooling);
		if (!TestTrue(*FString::Printf(TEXT("%s: the weapon fired on after the first jam"), Mode.Name), Times.Num() > Weapon.ShotsToJam))
		{
			continue;
		}
		FBalanceWeaponClock Clock(Weapon);
		for (int32 Shot = 0; Shot < Times.Num(); ++Shot)
		{
			TestEqual(*FString::Printf(TEXT("%s: time of shot %d"), Mode.Name, Shot + 1), Clock.Fire(), Times[Shot], 0.03f);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabItemWeaponExplosionTest, "TypicalShooter.BalanceLab.ItemWeapon.Explosion", ItemBuildFixture::Flags)
bool FBalanceLabItemWeaponExplosionTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabItemWeaponTest;
	FItem Gun = MakeGun(FMode());
	Gun.Own(TEXT("ExplosionDamage"), 20.f);
	const auto HitDamage = [&Gun](const float HeadMultiplier)
	{
		return BalanceItemWeapon::Make(SolveFrom({ Gun.At(0, 0) })[0], *GetDefault<UTestItemAttackAbility>(), 0.f).GetHitDamage(HeadMultiplier);
	};
	TestEqual(TEXT("Without a radius nothing explodes"), HitDamage(1.f), 10.f);
	Gun.Own(TEXT("ExplosionRadius"), 300.f);
	TestEqual(TEXT("The explosion adds to the hit"), HitDamage(1.f), 30.f);
	TestEqual(TEXT("... and the head multiplies only the hit"), HitDamage(2.f), 40.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabItemWeaponCritsTest, "TypicalShooter.BalanceLab.ItemWeapon.Crits", ItemBuildFixture::Flags)
bool FBalanceLabItemWeaponCritsTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabItemWeaponTest;
	FItem Gun = MakeGun(FMode());
	const auto Shots = [&Gun]
	{
		FBalanceEnemy Enemy;
		Enemy.Health = 60.f;
		const FBalanceWeapon Weapon = BalanceItemWeapon::Make(SolveFrom({ Gun.At(0, 0) })[0], *GetDefault<UTestItemAttackAbility>(), 0.f);
		return BalanceKill::GetShots(Weapon, Enemy, FBalanceShotHits::Make(Weapon, 1, 0)).Get(FBalanceShotsToKill()).Average;
	};
	TestEqual(TEXT("Without crits"), Shots(), 6.f);
	Gun.Own(TEXT("CritChance"), 100.f);
	TestEqual(TEXT("The weapon's own chance to crit: x1.5"), Shots(), 4.f);
	Gun.Own(TEXT("CritDamage"), 50.f);
	TestEqual(TEXT("... and its own crit damage: x2"), Shots(), 3.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabItemWeaponBuiltInTest, "TypicalShooter.BalanceLab.ItemWeapon.BuiltIn", ItemBuildFixture::Flags)
bool FBalanceLabItemWeaponBuiltInTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabItemWeaponTest;
	const FBalanceSetupStats Empty = BalanceSetup::Resolve({});
	if (!TestTrue(TEXT("Without a weapon the built-in one shoots"), Empty.Weapon.IsSet()))
	{
		return false;
	}
	TestTrue(TEXT("... and hurts"), Empty.Weapon->Stats.Damage.GetTotal() > 0.f);
	TestTrue(TEXT("... until it jams"), Empty.Weapon->ShotsToJam > 1 && Empty.Weapon->JamTime > 0.f);

	FBalanceSetupItem Gun;
	FItem Strong(TEXT("Weapon"), {});
	Strong.Own(TEXT("Damage"), 1000.f);
	Strong.Own(TEXT("HeatPerShot"), 100.f);
	Strong.Own(TEXT("MaxHeat"), 100.f);
	Strong.Own(TEXT("Cooling"), 10.f);
	Strong.Build.Ability = UTestItemAttackAbility::StaticClass();
	Gun.Manifest = Manifest(Strong);
	const FBalanceSetupStats Armed = BalanceSetup::Resolve({ Gun });
	const USlotCoolingAbility* Cooling = Cast<USlotCoolingAbility>(UBalanceLabSettings::Get().Character.LoadSynchronous()
		->GetDefaultObject<ATypicalShooterCharacter>()->GetWeaponCoolingAbility().GetDefaultObject());
	if (TestTrue(TEXT("The player has a cooling button"), Cooling && Cooling->ActiveCooling > 0.f) && Armed.Weapon.IsSet())
	{
		TestEqual(TEXT("A jam is cooled with the player's button too"), Armed.Weapon->JamTime, 100.f / (10.f + Cooling->ActiveCooling), 0.001f);
	}
	TestEqual(TEXT("A weapon in the slot replaces it"), Armed.Weapon.IsSet() ? Armed.Weapon->Stats.Damage.GetTotal() : 0.f, 1000.f);
	return true;
}

#endif
