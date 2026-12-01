// Passive armor (receiver abilities R9): incoming damage of every type is reduced by Armor / (Armor + 100) before it
// reaches health; without armor (or without the stats set) the damage passes whole.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "Engine/HitResult.h"
#include "Shooting/GasDamageReceiverComponent.h"
#include "Shooting/HealthAttributeSet.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamage.h"
#include "Stats/CharacterStatsAttributeSet.h"
#include "Tests/ShootingTestFixture.h"

namespace ShootingArmorTest
{
	struct FArmoredTarget
	{
		UAbilitySystemComponent* Asc = nullptr;
		UGasDamageReceiverComponent* Receiver = nullptr;

		explicit FArmoredTarget(const ShootingTest::FWorldFixture& F)
		{
			Asc = F.SpawnWithComponent<UAbilitySystemComponent>();
			AActor* Actor = Asc->GetOwner();
			Asc->InitAbilityActorInfo(Actor, Actor);
			Asc->AddSpawnedAttribute(NewObject<UHealthAttributeSet>(Actor));
			Asc->AddSpawnedAttribute(NewObject<UCharacterStatsAttributeSet>(Actor));
			Receiver = NewObject<UGasDamageReceiverComponent>(Actor);
			Receiver->RegisterComponent();
			Heal();
		}

		void Heal() const
		{
			Asc->SetNumericAttributeBase(UHealthAttributeSet::GetMaxHealthAttribute(), 100.f);
			Asc->SetNumericAttributeBase(UHealthAttributeSet::GetHealthAttribute(), 100.f);
		}

		/** Health lost to a hit of 40 physical + 20 acid. */
		float Hit() const
		{
			Heal();
			FShotDamage Damage;
			Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 40.f);
			Damage.Amounts.Add(ShootingTags::Damage_Type_Acid, 20.f);
			Receiver->ReceiveShotDamage(Damage, FHitResult());
			return 100.f - Asc->GetNumericAttribute(UHealthAttributeSet::GetHealthAttribute());
		}

		void SetArmor(const float Armor) const
		{
			Asc->SetNumericAttributeBase(UCharacterStatsAttributeSet::GetAttribute(ECharacterStat::Armor), Armor);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShootingArmorTest, "TypicalShooter.Shooting.Armor", ShootingTest::Flags)
bool FShootingArmorTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F;
	const ShootingArmorTest::FArmoredTarget Target(F);

	TestEqual(TEXT("No armor: the whole hit"), Target.Hit(), 60.f);
	Target.SetArmor(100.f);
	TestEqual(TEXT("100 armor halves every damage type (R9)"), Target.Hit(), 30.f);
	Target.SetArmor(300.f);
	TestEqual(TEXT("300 armor removes three quarters"), Target.Hit(), 15.f);
	return true;
}

#endif
