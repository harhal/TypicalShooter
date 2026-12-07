#include "PowerGrid/DefaultLoadout.h"

#include "PowerGrid/PowerGridFragment.h"
#include "PowerGrid/PowerSourceItems.h"
#include "PowerGrid/ReceiverSlots.h"
#include "Grenade/GrenadeGameplayAbility.h"
#include "Shield/ShieldGameplayAbility.h"
#include "Shooting/DefaultAttackSetup.h"
#include "Shooting/ShootingTags.h"
#include "UI/Style/ItemIcons.h"

#define LOCTEXT_NAMESPACE "DefaultLoadout"

namespace DefaultLoadout
{
	namespace Private
	{
		FInventoryItemManifest MakeManifest(const FPowerGrid_ItemFragment& Power, const FText& Name, const FText& Description)
		{
			FInfo_ItemFragment Info;
			Info.DisplayName = Name;
			Info.Description = Description;
			Info.Icon = ItemIcons::Find(ItemIcons::ForName(Name.ToString())); // pixel icon (HUD style R6)
			FInventoryItemManifest Manifest;
			Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FInfo_ItemFragment>(Info));
			Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FPowerGrid_ItemFragment>(Power));
			return Manifest;
		}

		FPowerGrid_ItemFragment MakeReceiver(const TSubclassOf<UGameplayAbility> Ability, const TArray<FAttackStatBonus>& BaseStats,
			const EReceiverSlot Type)
		{
			FPowerGrid_ItemFragment Power;
			Power.ItemType = EPowerItemType::Receiver;
			Power.Receiver.Type = Type;
			Power.Receiver.Ability = Ability;
			Power.Receiver.BaseStats = BaseStats;
			return Power;
		}

		/** A weapon receiver with its magazine (power sources R10). */
		FPowerGrid_ItemFragment MakeWeapon(const TSubclassOf<UGameplayAbility> Ability, const TArray<FAttackStatBonus>& BaseStats,
			const int32 Magazine, const float ReloadTime)
		{
			FPowerGrid_ItemFragment Power = MakeReceiver(Ability, BaseStats, EReceiverSlot::Weapon);
			Power.Receiver.MagazineSize = Magazine;
			Power.Receiver.ReloadTime = ReloadTime;
			return Power;
		}
	}

	FInventoryItemManifest MakeRifleReceiver()
	{
		using A = EAttackAttribute;
		return Private::MakeManifest(Private::MakeWeapon(UPrimaryAttackAbility::StaticClass(), {
				{ A::FireEndDistance, 8000.f }, { A::BurstInterval, 0.12f }, { A::ProjectileSpeed, 8000.f }, { A::DamagePhysical, 10.f },
				{ A::RecoilPitch, 0.35f }, { A::RecoilYaw, 0.15f }, { A::SpreadPerShot, 0.25f }, { A::SpreadMax, 2.5f },
				{ A::SpreadRecovery, 6.f } },
				30, 1.5f),
			LOCTEXT("RifleName", "Rifle Receiver"),
			LOCTEXT("RifleDescription", "Weapon receiver: automatic fire while held, 30 rounds, 1.5 s reload. Needs 1 power."));
	}

	FInventoryItemManifest MakeShotgunReceiver()
	{
		using A = EAttackAttribute;
		return Private::MakeManifest(Private::MakeWeapon(UShotgunAttackAbility::StaticClass(), {
				{ A::FireEndDistance, 3000.f }, { A::BurstInterval, 0.8f }, { A::ProjectileSpeed, 6000.f },
				{ A::GravityScale, 0.2f }, { A::DamagePhysical, 6.f }, { A::RecoilPitch, 2.5f }, { A::RecoilYaw, 0.6f },
				{ A::SpreadPerShot, 1.f }, { A::SpreadMax, 3.f }, { A::SpreadRecovery, 4.f } }, 6, 2.f),
			LOCTEXT("ShotgunName", "Shotgun Receiver"),
			LOCTEXT("ShotgunDescription", "Weapon receiver: seven pellets per shot, 6 shells, 2 s reload. Needs 1 power."));
	}

	FInventoryItemManifest MakeGrenadeReceiver()
	{
		FPowerGrid_ItemFragment Power = Private::MakeReceiver(UGrenadeGameplayAbility::StaticClass(), {}, EReceiverSlot::Grenade);
		FGrenadeParams& Grenade = Power.Receiver.Grenade;
		Grenade.ThrowSpeed = 1500.f;
		Grenade.FuseTime = 1.5f;
		Grenade.Radius = 400.f;
		Grenade.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 40.f);
		Grenade.Cooldown = 6.f;
		return Private::MakeManifest(Power, LOCTEXT("GrenadeName", "Grenade Receiver"),
			LOCTEXT("GrenadeDescription", "Grenade receiver: RMB / LT throws a bouncing grenade (40 damage, 4 m). Needs 1 power."));
	}

	FInventoryItemManifest MakeShieldReceiver()
	{
		FPowerGrid_ItemFragment Power = Private::MakeReceiver(UShieldGameplayAbility::StaticClass(), {}, EReceiverSlot::Shield);
		FShieldParams& Shield = Power.Receiver.Shield;
		Shield.Capacity = 60.f;
		Shield.Duration = 4.f;
		Shield.Cooldown = 8.f;
		return Private::MakeManifest(Power, LOCTEXT("ShieldName", "Shield Receiver"),
			LOCTEXT("ShieldDescription", "Shield receiver: Q / LB raises a shield that blocks 60 damage for 4 s. Needs 1 power."));
	}

	TArray<FStartingInventoryItem> MakeStartingItems()
	{
		return {
			{ PowerSourceItems::MakePainConverter(), FHhAxialCoord(0, 0) }, // no endless source (power sources R16)
			{ MakeRifleReceiver(), ReceiverSlots::GetLocation(EReceiverSlot::Weapon) },
			{ MakeGrenadeReceiver(), ReceiverSlots::GetLocation(EReceiverSlot::Grenade) },
			{ MakeShieldReceiver(), ReceiverSlots::GetLocation(EReceiverSlot::Shield) },
			// A spare weapon next to the core: swap it into the weapon slot to change the gun.
			{ MakeShotgunReceiver(), FHhAxialCoord(1, -1) } };
	}
}

#undef LOCTEXT_NAMESPACE
