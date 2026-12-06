// Shield (receiver abilities R17, R18): Q / LB raises the shield of a powered shield receiver for its duration; while up,
// the block behavior soaks incoming damage with its capacity before armor; spent or timed out, it goes down and the
// shield slot cools down. Shield stats change capacity, duration and cooldown. Ticking bare world, no PIE.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/HitResult.h"
#include "PowerGrid/ReceiverChargeComponent.h"
#include "PowerGrid/ReceiverCooldownsComponent.h"
#include "Shield/ShieldComponent.h"
#include "Shield/ShieldGameplayAbility.h"
#include "Shooting/GasDamageReceiverComponent.h"
#include "Shooting/HealthAttributeSet.h"
#include "Shooting/ShootingTags.h"
#include "Stats/CharacterStatsAttributeSet.h"
#include "Tests/PowerGridTestFixture.h"
#include "TypicalShooterCharacter.h"

namespace ShieldTest
{
	/** Armed character with health, a damage receiver, stats, a shield and slot cooldowns. */
	struct FShielded : PowerGridTest::FArmed
	{
		UShieldComponent* Shield = nullptr;
		UReceiverCooldownsComponent* Cooldowns = nullptr;
		UGasDamageReceiverComponent* Receiver = nullptr;

		explicit FShielded(const ShootingTest::FWorldFixture& F) : FArmed(F)
		{
			Asc->AddSpawnedAttribute(NewObject<UHealthAttributeSet>(Character));
			Asc->AddSpawnedAttribute(NewObject<UCharacterStatsAttributeSet>(Character));
			Shield = NewObject<UShieldComponent>(Character);
			Shield->RegisterComponent();
			Cooldowns = NewObject<UReceiverCooldownsComponent>(Character);
			Cooldowns->RegisterComponent();
			NewObject<UReceiverChargeComponent>(Character)->RegisterComponent();
			Receiver = NewObject<UGasDamageReceiverComponent>(Character);
			Receiver->RegisterComponent();
			Heal();
		}

		void Heal() const
		{
			Asc->SetNumericAttributeBase(UHealthAttributeSet::GetMaxHealthAttribute(), 1000.f);
			Asc->SetNumericAttributeBase(UHealthAttributeSet::GetHealthAttribute(), 1000.f);
		}

		/** Health lost to a hit of Amount physical. */
		float Hit(const float Amount) const
		{
			Heal();
			FShotDamage Damage;
			Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Amount);
			Receiver->ReceiveShotDamage(Damage, FHitResult());
			return 1000.f - Asc->GetNumericAttribute(UHealthAttributeSet::GetHealthAttribute());
		}

		void SetStat(const ECharacterStat Stat, const float Value) const
		{
			Asc->SetNumericAttributeBase(UCharacterStatsAttributeSet::GetAttribute(Stat), Value);
		}

		bool Activate() const
		{
			const FGameplayAbilitySpec* Spec = FindSpec(EAttackInputID::Shield);
			return Spec && Asc->TryActivateAbility(Spec->Handle);
		}
	};

	FShieldSnapshot Snapshot(const float Capacity, const float Duration, const float Cooldown)
	{
		FShieldParams Params;
		Params.Capacity = Capacity;
		Params.Duration = Duration;
		Params.Cooldown = Cooldown;
		FShieldSnapshot Result;
		Result.Capacity = Capacity;
		Result.Duration = Duration;
		Result.Cooldown = Cooldown;
		Result.Behavior = Params.Behavior;
		return Result;
	}

	/** Shield receiver: capacity 40, 1 s, cooldown 2 s. */
	FInventoryItemManifest ShieldReceiver()
	{
		FInventoryItemManifest Result = PowerGridTest::Manifest(EPowerItemType::Receiver, {}, EReceiverSlot::Shield);
		FPowerReceiverParams& Receiver = Result.Fragments[0].GetMutable<FPowerGrid_ItemFragment>().Receiver;
		Receiver.Ability = UShieldGameplayAbility::StaticClass();
		Receiver.Shield.Capacity = 40.f;
		Receiver.Shield.Duration = 1.f;
		Receiver.Shield.Cooldown = 2.f;
		return Result;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShieldBlockTest, "TypicalShooter.Shield.Block", ShootingTest::Flags)
bool FShieldBlockTest::RunTest(const FString& Parameters)
{
	using namespace ShieldTest;
	const ShootingTest::FWorldFixture F(true);
	const FShielded A(F);

	TestEqual(TEXT("Shield down: the whole hit"), A.Hit(30.f), 30.f);
	A.Shield->Raise(Snapshot(50.f, 5.f, 2.f));
	TestTrue(TEXT("Raised"), A.Shield->IsUp());
	TestEqual(TEXT("The shield stops a hit within its capacity (R18)"), A.Hit(30.f), 0.f);
	TestEqual(TEXT("... spending the capacity"), A.Shield->GetCapacity(), 20.f);
	TestEqual(TEXT("What the capacity cannot hold passes"), A.Hit(30.f), 10.f);
	TestFalse(TEXT("Spent: the shield goes down"), A.Shield->IsUp());
	TestEqual(TEXT("... and the shield slot cools down (R17)"), A.Cooldowns->GetRemaining(EReceiverSlot::Shield), 2.f, 0.01f);

	A.SetStat(ECharacterStat::Armor, 100.f);
	A.Shield->Raise(Snapshot(20.f, 5.f, 2.f));
	TestEqual(TEXT("Armor reduces what passes the shield (R9, R18)"), A.Hit(60.f), 20.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShieldDurationTest, "TypicalShooter.Shield.Duration", ShootingTest::Flags)
bool FShieldDurationTest::RunTest(const FString& Parameters)
{
	using namespace ShieldTest;
	const ShootingTest::FWorldFixture F(true);
	const FShielded A(F);
	A.Shield->Raise(Snapshot(50.f, 0.5f, 3.f));
	F.Tick(0.3f);
	TestTrue(TEXT("Up during its duration"), A.Shield->IsUp());
	TestTrue(TEXT("Its remaining time runs down"), A.Shield->GetRemainingTime() > 0.f && A.Shield->GetRemainingTime() < 0.5f);
	F.Tick(0.3f);
	TestFalse(TEXT("Down when the time is up (R18)"), A.Shield->IsUp());
	TestTrue(TEXT("... then the cooldown"), A.Cooldowns->GetRemaining(EReceiverSlot::Shield) > 2.5f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShieldAbilityTest, "TypicalShooter.Shield.Ability", ShootingTest::Flags)
bool FShieldAbilityTest::RunTest(const FString& Parameters)
{
	using namespace ShieldTest;
	const ShootingTest::FWorldFixture F(true);
	const FShielded A(F);
	FInventoryItemManifest Source = PowerGridTest::Manifest(EPowerItemType::Source);
	FPowerSourceParams& SourceParams = Source.Fragments[0].GetMutable<FPowerGrid_ItemFragment>().Source;
	SourceParams.Capacity = 5;
	UInventoryItem* Core = A.Inventory->AddItem(Source, FHhAxialCoord(0, 0));
	UInventoryItem* Receiver = A.Inventory->AddItem(ShieldReceiver(), ReceiverSlots::GetLocation(EReceiverSlot::Shield));
	F.Tick(1.f / 60.f);

	TestNotNull(TEXT("The shield receiver grants the shield on the shield button (R5)"), A.FindSpec(EAttackInputID::Shield));
	TestTrue(TEXT("Activate"), A.Activate());
	TestTrue(TEXT("The shield is up"), A.Shield->IsUp());
	TestEqual(TEXT("... with the receiver's capacity"), A.Shield->GetMaxCapacity(), 40.f);
	TestEqual(TEXT("Charged from the source on arrival, for 1 charge (power sources R8)"), Core->GetCharge(), 4);
	TestEqual(TEXT("Raising spends the stored charge (power sources R11)"), Receiver->GetCharge(), 0);
	TestFalse(TEXT("A second press while it is up does nothing (R17)"), A.Activate());
	TestEqual(TEXT("... costs nothing and no recharge while it is up"), Core->GetCharge(), 4);

	F.Tick(1.1f);
	TestFalse(TEXT("Down after its duration"), A.Shield->IsUp());
	TestFalse(TEXT("No shield during the cooldown"), A.Activate());
	TestEqual(TEXT("... nor a recharge"), Receiver->GetCharge(), 0);

	A.SetStat(ECharacterStat::ShieldStrength, 50.f);
	A.SetStat(ECharacterStat::ShieldDuration, 100.f);
	F.Tick(2.f);
	TestEqual(TEXT("After the cooldown it recharged, paying 1"), Core->GetCharge(), 3);
	TestTrue(TEXT("Raised again after the cooldown"), A.Activate());
	TestEqual(TEXT("Shield Strength scales the capacity"), A.Shield->GetMaxCapacity(), 60.f);
	TestEqual(TEXT("Shield Duration scales the duration"), A.Shield->GetDuration(), 2.f);

	TestNotNull(TEXT("The player character has a shield"), GetDefault<ATypicalShooterCharacter>()->FindComponentByClass<UShieldComponent>());
	return true;
}

#endif
