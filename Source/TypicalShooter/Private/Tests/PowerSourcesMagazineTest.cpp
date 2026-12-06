// Weapon magazine (power sources R10): a weapon receiver's stored charge is its magazine; every shot spends a round,
// an empty magazine reloads by itself - the feeding sources pay at the start, the magazine is loaded after the reload
// time (the weapon slot's cooldown), even if the power is gone meanwhile; a manual reload drops the rounds left.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Shooting/AttackInputComponent.h"
#include "Tests/PowerSourcesTestFixture.h"

namespace PowerSourcesMagazineTest
{
	FInventoryItemManifest Weapon(const int32 Magazine, const float ReloadTime, const int32 ShotsPerBurst = 1)
	{
		const TArray<FAttackStatBonus> Stats = {
			{ EAttackAttribute::BurstInterval, 0.1f }, { EAttackAttribute::ShotsPerBurst, static_cast<float>(ShotsPerBurst) } };
		FInventoryItemManifest Result = PowerGridTest::Manifest(EPowerItemType::Receiver, Stats);
		FPowerReceiverParams& Receiver = Result.Fragments[0].GetMutable<FPowerGrid_ItemFragment>().Receiver;
		Receiver.MagazineSize = Magazine;
		Receiver.ReloadTime = ReloadTime;
		return Result;
	}

	struct FGunner : PowerGridTest::FArmed
	{
		const ShootingTest::FWorldFixture& World;
		UReceiverChargeComponent* Charge = nullptr;

		explicit FGunner(const ShootingTest::FWorldFixture& F) : FArmed(F), World(F)
		{
			Charge = Character->FindComponentByClass<UReceiverChargeComponent>();
		}

		/** Presses fire once and lets the burst end. */
		bool Fire() const
		{
			const FGameplayAbilitySpec* Spec = FindSpec(EAttackInputID::PrimaryAttack);
			const bool bFired = Spec && Asc->TryActivateAbility(Spec->Handle);
			World.Tick(0.2f);
			return bFired;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesMagazineTest, "TypicalShooter.PowerSources.Magazine.ReloadCycle", ShootingTest::Flags)
bool FPowerSourcesMagazineTest::RunTest(const FString& Parameters)
{
	using namespace PowerSourcesMagazineTest;
	const ShootingTest::FWorldFixture F(true);
	const FGunner A(F);
	UInventoryItem* Core = A.Inventory->AddItem(PowerSourcesTest::Converter(EPowerSourceRefill::None, 3), FHhAxialCoord(0, 0));
	UInventoryItem* Gun = A.Inventory->AddItem(Weapon(2, 1.f), ReceiverSlots::GetLocation(EReceiverSlot::Weapon));

	TestTrue(TEXT("A new weapon reloads at once (R10)"), A.Charge->IsReloading(EReceiverSlot::Weapon));
	TestEqual(TEXT("... the source paid at the start"), Core->GetCharge(), 2);
	TestEqual(TEXT("... the magazine is still empty"), Gun->GetCharge(), 0);
	TestFalse(TEXT("No shot while reloading"), A.Fire());
	F.Tick(1.f);
	TestEqual(TEXT("Loaded after the reload time"), Gun->GetCharge(), 2);
	TestFalse(TEXT("... reload over"), A.Charge->IsReloading(EReceiverSlot::Weapon));

	TestTrue(TEXT("Shot 1"), A.Fire());
	TestEqual(TEXT("A shot spends a round"), Gun->GetCharge(), 1);
	TestEqual(TEXT("Rounds cost the sources nothing"), Core->GetCharge(), 2);
	TestFalse(TEXT("A partly spent magazine does not reload by itself"), A.Charge->IsReloading(EReceiverSlot::Weapon));
	TestTrue(TEXT("Shot 2"), A.Fire());
	TestTrue(TEXT("Empty: it reloads by itself"), A.Charge->IsReloading(EReceiverSlot::Weapon));
	TestEqual(TEXT("... paying 1"), Core->GetCharge(), 1);
	F.Tick(1.f);
	TestEqual(TEXT("Loaded again"), Gun->GetCharge(), 2);

	TestFalse(TEXT("A full magazine does not reload on request"), A.Charge->RequestReload());
	TestTrue(TEXT("Shot 3"), A.Fire());
	TestTrue(TEXT("A partly spent one does (R10)"), A.Charge->RequestReload());
	TestEqual(TEXT("... dropping the round left"), Gun->GetCharge(), 0);
	TestEqual(TEXT("The source paid its last and is off"), Core->GetCharge(), 0);
	F.Tick(1.1f);
	TestEqual(TEXT("A paid reload completes without power"), Gun->GetCharge(), 2);
	TestTrue(TEXT("Charged without power: it still fires (R9)"), A.Fire());
	TestTrue(TEXT("... the magazine to the end"), A.Fire());
	F.Tick(1.1f);
	TestEqual(TEXT("Without power no reload: empty"), Gun->GetCharge(), 0);
	TestNull(TEXT("... and no attack"), A.FindSpec(EAttackInputID::PrimaryAttack));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesMagazineBurstTest, "TypicalShooter.PowerSources.Magazine.BurstStopsWhenEmpty", ShootingTest::Flags)
bool FPowerSourcesMagazineBurstTest::RunTest(const FString& Parameters)
{
	using namespace PowerSourcesMagazineTest;
	const ShootingTest::FWorldFixture F(true);
	const FGunner A(F);
	A.Inventory->AddItem(PowerGridTest::Manifest(EPowerItemType::Source), FHhAxialCoord(0, 0));
	UInventoryItem* Gun = A.Inventory->AddItem(Weapon(2, 0.5f, 3), ReceiverSlots::GetLocation(EReceiverSlot::Weapon));
	F.Tick(0.6f);
	TestEqual(TEXT("Loaded"), Gun->GetCharge(), 2);
	TestTrue(TEXT("Fire a burst of 3"), A.Fire());
	TestEqual(TEXT("The burst stops with the magazine: 2 shots"), A.Projectiles.Num(), 2);
	TestTrue(TEXT("... and the weapon reloads"), A.Charge->IsReloading(EReceiverSlot::Weapon));
	F.Tick(0.6f);
	TestEqual(TEXT("A source without charges pays nothing, the magazine loads all the same"), Gun->GetCharge(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesMagazineInputTest, "TypicalShooter.PowerSources.Magazine.ReloadInput", ShootingTest::Flags)
bool FPowerSourcesMagazineInputTest::RunTest(const FString& Parameters)
{
	using namespace PowerSourcesMagazineTest;
	const ShootingTest::FWorldFixture F(true);
	const FGunner A(F);
	UAttackInputComponent* Input = NewObject<UAttackInputComponent>(A.Character);
	Input->RegisterComponent();
	A.Inventory->AddItem(PowerGridTest::Manifest(EPowerItemType::Source), FHhAxialCoord(0, 0));
	UInventoryItem* Gun = A.Inventory->AddItem(Weapon(3, 0.5f), ReceiverSlots::GetLocation(EReceiverSlot::Weapon));
	F.Tick(0.6f);

	Input->HandleReload();
	TestFalse(TEXT("R / B with a full magazine does nothing"), A.Charge->IsReloading(EReceiverSlot::Weapon));
	TestTrue(TEXT("Shot"), A.Fire());
	Input->HandleReload();
	TestTrue(TEXT("R / B reloads a partly spent magazine (R10)"), A.Charge->IsReloading(EReceiverSlot::Weapon));
	TestEqual(TEXT("... dropping the rounds left"), Gun->GetCharge(), 0);
	F.Tick(0.6f);
	TestEqual(TEXT("Loaded"), Gun->GetCharge(), 3);
	return true;
}

#endif
