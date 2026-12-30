// An owner with health whose shield slot works, for the tests of the shield and of the balance lab.

#pragma once

#include "Tests/ItemAbilityFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/HitResult.h"
#include "ItemAbilities/SlotAbilityComponent.h"
#include "ItemBuild/ItemBuildTags.h"
#include "Shield/ItemShieldAbility.h"
#include "Shooting/GasDamageReceiverComponent.h"
#include "Shooting/HealthAttributeSet.h"
#include "Shooting/ShootingTags.h"
#include "Stats/CharacterStatsAttributeSet.h"

namespace ItemBuildFixture
{
	/** Stops 100, cools 10 per second, a port for a radiator on the right. */
	inline FItem MakeShield(const float Armor = 0.f)
	{
		FItem Shield(TEXT("Shield"), { Port(EHexFace::Right, TEXT("Radiator")) });
		Shield.Own(TEXT("MaxHeat"), 100.f);
		Shield.Own(TEXT("Cooling"), 10.f);
		Shield.Own(TEXT("Armor"), Armor);
		Shield.Build.Ability = UItemShieldAbility::StaticClass();
		return Shield;
	}

	/** An owner with health and stats whose items shield it. */
	struct FShieldFixture : FAbilityFixture
	{
		UGasDamageReceiverComponent* Receiver = nullptr;

		FShieldFixture() : FAbilityFixture(FItem(TEXT("Weapon"), {}))
		{
			Asc->AddSpawnedAttribute(NewObject<UHealthAttributeSet>(Actor));
			Asc->AddSpawnedAttribute(NewObject<UCharacterStatsAttributeSet>(Actor));
			USlotAbilityComponent* Slots = NewObject<USlotAbilityComponent>(Actor, TEXT("Slot Abilities"));
			Slots->RegisterComponent();
			Slots->AddBasicAbility(ItemBuildTags::Item_Role_Shield, nullptr, INDEX_NONE);
			Receiver = NewObject<UGasDamageReceiverComponent>(Actor);
			Receiver->RegisterComponent();
		}

		UInventoryItem* PutShield(const FItem& Shield) const { return Put(Shield, 3, 0); }

		/** Health lost to a hit of Amount, half of it acid. */
		float Hit(const float Amount) const
		{
			Asc->SetNumericAttributeBase(UHealthAttributeSet::GetMaxHealthAttribute(), 1000.f);
			Asc->SetNumericAttributeBase(UHealthAttributeSet::GetHealthAttribute(), 1000.f);
			FShotDamage Damage;
			Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Amount / 2.f);
			Damage.Amounts.Add(ShootingTags::Damage_Type_Acid, Amount / 2.f);
			Receiver->ReceiveShotDamage(Damage, FHitResult());
			return 1000.f - Asc->GetNumericAttribute(UHealthAttributeSet::GetHealthAttribute());
		}

		float Armor() const { return Asc->GetNumericAttribute(UCharacterStatsAttributeSet::GetAttribute(ECharacterStat::Armor)); }
		void Wait(const float Seconds) const { World->TimeSeconds += Seconds; }
	};
}

#endif
