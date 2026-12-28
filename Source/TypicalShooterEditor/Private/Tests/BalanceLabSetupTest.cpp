// The balance lab resolves a setup like the game does (BalanceLab R2): the same items are given to a character in a bare
// world, and both results are compared.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BalanceLab/BalanceSetup.h"
#include "PowerGrid/PowerEffectsComponent.h"
#include "PowerGrid/PowerEffectsFragment.h"
#include "PowerGrid/PowerResourceFragment.h"
#include "PowerGrid/ReceiverSlots.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/WeaponStats.h"
#include "Tests/PowerGridTestFixture.h"
#include "Tests/ReceiverTestParams.h"

namespace BalanceLabSetupTest
{
	FPowerGrid_ItemFragment& Power(FInventoryItemManifest& Manifest)
	{
		return Manifest.Fragments[0].GetMutable<FPowerGrid_ItemFragment>();
	}

	FBalanceSetupItem Source(const int32 SourcePower)
	{
		FBalanceSetupItem Item;
		Item.Manifest = PowerGridTest::Manifest(EPowerItemType::Source);
		Power(Item.Manifest).Source.Power = SourcePower;
		return Item;
	}

	FBalanceSetupItem Receiver(const EReceiverSlot Type, const EReceiverSlot Slot, const int32 RequiredPower)
	{
		FBalanceSetupItem Item;
		Item.Manifest = PowerGridTest::Manifest(EPowerItemType::Receiver,
			{ { EAttackAttribute::DamagePhysical, 10.f }, { EAttackAttribute::BurstInterval, 0.12f } }, Type);
		Power(Item.Manifest).Receiver.RequiredPower = RequiredPower;
		Power(Item.Manifest).Receiver.MagazineSize = 30;
		Power(Item.Manifest).Receiver.Shield = ReceiverTestParams::Shield();
		Power(Item.Manifest).Receiver.Grenade = ReceiverTestParams::Grenade();
		Item.Location = ReceiverSlots::GetLocation(Slot);
		return Item;
	}

	/** Connector with one open face and a step per {threshold, stat, value}. */
	FBalanceSetupItem Amplifier(const FHhAxialCoord& Location, const EHexFace OpenFace, const int32 Rotation,
		const TArray<TTuple<int32, ECharacterStat, float>>& Steps)
	{
		FBalanceSetupItem Item;
		Item.Manifest = PowerGridTest::Manifest(EPowerItemType::Connector);
		Power(Item.Manifest).OpenFaces = 1 << static_cast<int32>(OpenFace);
		FPowerEffects_ItemFragment Effects;
		for (const TTuple<int32, ECharacterStat, float>& Step : Steps)
		{
			FPowerThresholdEffect& Effect = Effects.Effects.AddDefaulted_GetRef();
			Effect.Threshold = Step.Get<0>();
			Effect.StatBonuses.Add({ Step.Get<1>(), Step.Get<2>() });
		}
		Item.Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FPowerEffects_ItemFragment>(Effects));
		Item.Location = Location;
		Item.Rotation = Rotation;
		return Item;
	}

	/** A character of the game holding the setup. */
	struct FHolder : PowerGridTest::FArmed
	{
		UPowerGridComponent* Grid = nullptr;

		FHolder(const ShootingTest::FWorldFixture& F, const TArray<FBalanceSetupItem>& Items) : FArmed(F)
		{
			Asc->AddSpawnedAttribute(NewObject<UCharacterStatsAttributeSet>(Character));
			NewObject<UPowerEffectsComponent>(Character)->RegisterComponent();
			Grid = Character->FindComponentByClass<UPowerGridComponent>();
			for (const FBalanceSetupItem& Item : Items)
			{
				Inventory->RotateItem(Inventory->AddItem(Item.Manifest, Item.Location), Item.Rotation);
			}
		}
	};

	void Compare(FAutomationTestBase& Test, const TCHAR* Name, const TArray<FBalanceSetupItem>& Items)
	{
		const ShootingTest::FWorldFixture F(true);
		const FHolder Holder(F, Items);
		const FBalanceSetupStats Stats = BalanceSetup::Resolve(Items);
		auto Label = [Name](const FString& What) { return FString::Printf(TEXT("%s: %s"), Name, *What); };

		for (int32 Index = 0; Index < static_cast<int32>(ECharacterStat::Count); ++Index)
		{
			const ECharacterStat Stat = static_cast<ECharacterStat>(Index);
			Test.TestEqual(*Label(UEnum::GetValueAsString(Stat)), Stats.Bonuses.Get(Stat), CharacterStats::Get(*Holder.Asc, Stat));
		}
		// Without a working receiver the lab arms the player with the built-in weapon (ItemUpgrades R2a).
		const bool bReceiver = Stats.Weapon.IsSet() && Stats.Supply.Receivers.Contains(EReceiverSlot::Weapon);
		Test.TestEqual(*Label(TEXT("weapon works")), bReceiver, Holder.Grid->GetActiveReceiver(EReceiverSlot::Weapon) != nullptr);
		Test.TestEqual(*Label(TEXT("grenade works")), Stats.Grenade.IsSet(), Holder.Grid->GetActiveReceiver(EReceiverSlot::Grenade) != nullptr);
		Test.TestEqual(*Label(TEXT("shield works")), Stats.Shield.IsSet(), Holder.Grid->GetActiveReceiver(EReceiverSlot::Shield) != nullptr);
		for (const EReceiverSlot Slot : ReceiverSlots::GetAll())
		{
			const UInventoryItem* Active = Holder.Grid->GetActiveReceiver(Slot);
			const FBalanceSupply::FReceiver* Supply = Stats.Supply.Receivers.Find(Slot);
			if (Test.TestEqual(*Label(TEXT("receiver has a supply")), Supply != nullptr, Active != nullptr) && Supply)
			{
				Test.TestEqual(*Label(TEXT("sources feeding it")), Supply->Sources.Num(), Holder.Grid->GetFeedingSources(Active).Num());
			}
		}
		if (bReceiver)
		{
			const FAttackStats Expected = WeaponStats::Read(*Holder.Asc, EAttackSlot::Primary);
			Test.TestEqual(*Label(TEXT("damage")), Stats.Weapon->Stats.Damage.GetTotal(), Expected.Damage.GetTotal(), 0.001f);
			Test.TestEqual(*Label(TEXT("burst interval")), Stats.Weapon->Stats.BurstInterval, Expected.BurstInterval, 0.0001f);
			Test.TestEqual(*Label(TEXT("projectile speed (neutral value)")), Stats.Weapon->Stats.ProjectileSpeed, Expected.ProjectileSpeed);
			Test.TestEqual(*Label(TEXT("magazine")), Stats.Weapon->MagazineSize, 30);
		}
		if (Stats.Shield.IsSet())
		{
			const FShieldSnapshot Expected = FShieldSnapshot::Make(ReceiverTestParams::Shield(), *Holder.Asc);
			Test.TestEqual(*Label(TEXT("shield capacity")), Stats.Shield->Capacity, Expected.Capacity, 0.001f);
			Test.TestEqual(*Label(TEXT("shield cooldown")), Stats.Shield->Cooldown, Expected.Cooldown, 0.001f);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabSetupMatchesCharacterTest, "TypicalShooter.BalanceLab.Setup.MatchesCharacter", ShootingTest::Flags)
bool FBalanceLabSetupMatchesCharacterTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabSetupTest;
	using S = EReceiverSlot;
	const FBalanceSetupItem Weapon = Receiver(S::Weapon, S::Weapon, 2);
	const TArray<TTuple<int32, ECharacterStat, float>> Steps = {
		{ 1, ECharacterStat::WeaponDamage, 50.f }, { 2, ECharacterStat::ShieldStrength, 25.f }, { 9, ECharacterStat::FireRate, 40.f } };

	Compare(*this, TEXT("Powered"), { Source(2), Weapon, Receiver(S::Grenade, S::Grenade, 1), Receiver(S::Shield, S::Shield, 1) });
	Compare(*this, TEXT("Too little power"), { Source(1), Weapon });
	Compare(*this, TEXT("Wrong slot"), { Source(2), Receiver(S::Shield, S::Weapon, 1) });
	// Every rotation of a one-faced amplifier next to the source: exactly one of them is fed.
	int32 Fed = 0;
	for (int32 Rotation = 0; Rotation < 6; ++Rotation)
	{
		const TArray<FBalanceSetupItem> Items = { Source(2), Weapon, Receiver(S::Shield, S::Shield, 1),
			Amplifier(FHhAxialCoord(-1, 0), static_cast<EHexFace>(0), Rotation, Steps) };
		Compare(*this, *FString::Printf(TEXT("Amplifier rotated %d"), Rotation), Items);
		const FBalanceSetupStats Stats = BalanceSetup::Resolve(Items);
		Fed += Stats.Bonuses.Get(ECharacterStat::WeaponDamage) == 50.f && Stats.Bonuses.Get(ECharacterStat::FireRate) == 0.f ? 1 : 0;
	}
	TestEqual(TEXT("Rotations that feed the amplifier"), Fed, 1);

	FBalanceSetupItem Converter = Source(2);
	Power(Converter.Manifest).Source.Capacity = 4;
	auto Resource = [](const EPowerResourceKind Kind)
	{
		FPowerResource_ItemFragment Fragment;
		Fragment.Kind = Kind;
		FBalanceSetupItem Item;
		Item.Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FPowerResource_ItemFragment>(Fragment));
		return Item;
	};
	const FBalanceSupply Supply = BalanceSetup::Resolve({ Converter, Weapon, Resource(EPowerResourceKind::Battery),
		Resource(EPowerResourceKind::Battery), Resource(EPowerResourceKind::Soul) }).Supply;
	TestEqual(TEXT("Batteries"), Supply.NumBatteries, 2);
	TestEqual(TEXT("Souls"), Supply.NumSouls, 1);
	if (TestEqual(TEXT("Sources"), Supply.Sources.Num(), 1) && TestTrue(TEXT("The weapon is fed"), Supply.Receivers.Contains(S::Weapon)))
	{
		TestEqual(TEXT("Capacity of the source"), Supply.Sources[0].Capacity, 4);
		TestEqual(TEXT("Power the weapon needs"), Supply.Receivers[S::Weapon].RequiredPower, 2);
	}
	return true;
}

#endif
