// Grenade ability (receiver abilities R4, R5, R13, R16): a powered grenade receiver in the grenade slot grants a throw
// on RMB / LT; a press throws a series of pattern throws, then the slot cools down (Grenade Cooldown shortens it);
// every throw is a use that the feeding sources pay for. Ticking bare world, no PIE.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Grenade/GrenadeGameplayAbility.h"
#include "Grenade/GrenadeProjectile.h"
#include "PowerGrid/ReceiverCooldownsComponent.h"
#include "PowerGrid/SourceAmmoComponent.h"
#include "Shooting/AmmoAttributeSet.h"
#include "Shooting/ShootingTags.h"
#include "Stats/CharacterStatsAttributeSet.h"
#include "Tests/PowerGridTestFixture.h"
#include "TypicalShooterCharacter.h"

namespace GrenadeAbilityTest
{
	/** Grenade receiver: 2 grenades per throw, 2 throws 0.1 s apart, 1 s cooldown, long fuse. */
	FInventoryItemManifest GrenadeReceiver()
	{
		FInventoryItemManifest Result = PowerGridTest::Manifest(EPowerItemType::Receiver, {}, EReceiverSlot::Grenade);
		FPowerReceiverParams& Receiver = Result.Fragments[0].GetMutable<FPowerGrid_ItemFragment>().Receiver;
		Receiver.Ability = UGrenadeGameplayAbility::StaticClass();
		Receiver.Grenade.Pattern.Offsets = { FVector2D(-5.f, 0.f), FVector2D(5.f, 0.f) };
		Receiver.Grenade.ThrowsPerSeries = 2;
		Receiver.Grenade.ThrowInterval = 0.1f;
		Receiver.Grenade.Cooldown = 1.f;
		Receiver.Grenade.FuseTime = 10.f;
		return Result;
	}

	struct FThrower : PowerGridTest::FArmed
	{
		TArray<TWeakObjectPtr<AGrenadeProjectile>> Grenades;
		UReceiverCooldownsComponent* Cooldowns = nullptr;

		explicit FThrower(const ShootingTest::FWorldFixture& F) : FArmed(F)
		{
			Asc->AddSpawnedAttribute(NewObject<UCharacterStatsAttributeSet>(Character));
			Asc->AddSpawnedAttribute(NewObject<UAmmoAttributeSet>(Character));
			Asc->SetNumericAttributeBase(UAmmoAttributeSet::GetReserveAttribute(ShootingTags::Ammo_Grenade), 10.f);
			NewObject<USourceAmmoComponent>(Character)->RegisterComponent();
			Cooldowns = NewObject<UReceiverCooldownsComponent>(Character);
			Cooldowns->RegisterComponent();
			F.World->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([this](AActor* Spawned)
			{
				if (AGrenadeProjectile* Grenade = Cast<AGrenadeProjectile>(Spawned))
				{
					Grenades.Add(Grenade);
				}
			}));
		}

		bool Throw() const
		{
			const FGameplayAbilitySpec* Spec = FindSpec(EAttackInputID::Grenade);
			return Spec && Asc->TryActivateAbility(Spec->Handle);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGrenadeAbilitySeriesTest, "TypicalShooter.Grenade.Ability.SeriesAndCooldown", ShootingTest::Flags)
bool FGrenadeAbilitySeriesTest::RunTest(const FString& Parameters)
{
	using namespace GrenadeAbilityTest;
	const ShootingTest::FWorldFixture F(true);
	FThrower A(F);
	A.Inventory->AddItem(PowerGridTest::Manifest(EPowerItemType::Source), FHhAxialCoord(0, 0));
	A.Inventory->AddItem(GrenadeReceiver(), ReceiverSlots::GetLocation(EReceiverSlot::Grenade));
	F.Tick(1.f / 60.f);

	const FGameplayAbilitySpec* Spec = A.FindSpec(EAttackInputID::Grenade);
	TestNotNull(TEXT("The grenade receiver grants a throw on the grenade button (R5)"), Spec);
	TestTrue(TEXT("Throw"), A.Throw());
	TestEqual(TEXT("A throw: one grenade per pattern point (R13)"), A.Grenades.Num(), 2);
	F.Tick(0.15f);
	TestEqual(TEXT("The series throws again after the interval"), A.Grenades.Num(), 4);
	F.Tick(0.2f);
	TestEqual(TEXT("... and stops after the series"), A.Grenades.Num(), 4);

	TestTrue(TEXT("The slot cools down (R16)"), A.Cooldowns->GetRemaining(EReceiverSlot::Grenade) > 0.5f);
	TestFalse(TEXT("No throw during the cooldown"), A.Throw());
	// The next cooldown is shorter with the stat: 1 s x (1 - 50 %).
	A.Asc->SetNumericAttributeBase(UCharacterStatsAttributeSet::GetAttribute(ECharacterStat::GrenadeCooldown), 50.f);
	F.Tick(0.9f);
	TestTrue(TEXT("Thrown again after the cooldown"), A.Throw());

	F.Tick(0.3f); // series over
	const float Remaining = A.Cooldowns->GetRemaining(EReceiverSlot::Grenade);
	TestTrue(FString::Printf(TEXT("Grenade Cooldown shortens it (%.2f s left)"), Remaining), Remaining > 0.f && Remaining <= 0.5f);

	TestNotNull(TEXT("The player character keeps receiver cooldowns"),
		GetDefault<ATypicalShooterCharacter>()->FindComponentByClass<UReceiverCooldownsComponent>());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGrenadeAbilityClipTest, "TypicalShooter.Grenade.Ability.UsesClip", ShootingTest::Flags)
bool FGrenadeAbilityClipTest::RunTest(const FString& Parameters)
{
	using namespace GrenadeAbilityTest;
	const ShootingTest::FWorldFixture F(true);
	FThrower A(F);
	FInventoryItemManifest Source = PowerGridTest::Manifest(EPowerItemType::Source);
	FPowerSourceParams& SourceParams = Source.Fragments[0].GetMutable<FPowerGrid_ItemFragment>().Source;
	SourceParams.AmmoType = ShootingTags::Ammo_Grenade;
	SourceParams.Capacity = 5;
	SourceParams.RechargeDelay = 100.f;
	UInventoryItem* Core = A.Inventory->AddItem(Source, FHhAxialCoord(0, 0));
	A.Inventory->AddItem(GrenadeReceiver(), ReceiverSlots::GetLocation(EReceiverSlot::Grenade));
	F.Tick(1.f / 60.f);

	TestEqual(TEXT("The source took its clip"), Core->GetClip(), 5);
	TestTrue(TEXT("Throw"), A.Throw());
	TestEqual(TEXT("The first throw is one use, whatever the grenade count (R4)"), Core->GetClip(), 4);
	F.Tick(0.15f);
	TestEqual(TEXT("Every throw of the series is a use"), Core->GetClip(), 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGrenadeAbilitySlotTest, "TypicalShooter.Grenade.Ability.OnlyInGrenadeSlot", ShootingTest::Flags)
bool FGrenadeAbilitySlotTest::RunTest(const FString& Parameters)
{
	using namespace GrenadeAbilityTest;
	const ShootingTest::FWorldFixture F(true);
	FThrower A(F);
	A.Inventory->AddItem(PowerGridTest::Manifest(EPowerItemType::Source), FHhAxialCoord(0, 0));
	UInventoryItem* Receiver = A.Inventory->AddItem(GrenadeReceiver(), ReceiverSlots::GetLocation(EReceiverSlot::Weapon));
	TestNull(TEXT("In the weapon slot a grenade receiver grants nothing (R2)"), A.FindSpec(EAttackInputID::Grenade));
	TestNull(TEXT("... not even the weapon button"), A.FindSpec(EAttackInputID::PrimaryAttack));
	A.Inventory->MoveItem(Receiver, ReceiverSlots::GetLocation(EReceiverSlot::Grenade));
	TestNotNull(TEXT("In its slot it does"), A.FindSpec(EAttackInputID::Grenade));
	return true;
}

#endif
