// Character stats: armor is a GAS attribute, zero by default; the formulas of crits and armor. Bare game world, no PIE.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "Stats/CharacterStats.h"
#include "Stats/CharacterStatsAttributeSet.h"
#include "Tests/ShootingTestFixture.h"
#include "TypicalShooterCharacter.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCharacterStatsArmorTest, "TypicalShooter.Stats.Armor", ShootingTest::Flags)
bool FCharacterStatsArmorTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F;
	UAbilitySystemComponent* Asc = F.SpawnWithComponent<UAbilitySystemComponent>();
	Asc->InitAbilityActorInfo(Asc->GetOwner(), Asc->GetOwner());
	TestEqual(TEXT("Without the set there is no armor (enemies)"), CharacterStats::GetArmor(*Asc), 0.f);
	Asc->AddSpawnedAttribute(NewObject<UCharacterStatsAttributeSet>(Asc->GetOwner()));
	TestEqual(TEXT("Zero by default"), CharacterStats::GetArmor(*Asc), 0.f);
	Asc->SetNumericAttributeBase(UCharacterStatsAttributeSet::GetArmorAttribute(), 25.f);
	TestEqual(TEXT("The armor of the set"), CharacterStats::GetArmor(*Asc), 25.f);
	TestNotNull(TEXT("The player character has the stats set"),
		Cast<UCharacterStatsAttributeSet>(GetMutableDefault<ATypicalShooterCharacter>()->GetDefaultSubobjectByName(TEXT("Character Stats"))));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCharacterStatsFormulasTest, "TypicalShooter.Stats.Formulas", ShootingTest::Flags)
bool FCharacterStatsFormulasTest::RunTest(const FString& Parameters)
{
	using namespace CharacterStats;
	TestEqual(TEXT("Crit chance: percentage points"), CritChance(25.f), 0.25f);
	TestEqual(TEXT("Crit chance is clamped to 100 %"), CritChance(150.f), 1.f);
	TestEqual(TEXT("Crit chance is clamped to 0"), CritChance(-10.f), 0.f);

	TestEqual(TEXT("Crit multiplier: 1.5 base (R10)"), CritMultiplier(0.f), 1.5f);
	TestEqual(TEXT("Crit damage adds to the multiplier"), CritMultiplier(50.f), 2.f);

	TestEqual(TEXT("Armor: no armor, no reduction (R9)"), ArmorReduction(0.f), 0.f);
	TestEqual(TEXT("Armor: armor / (armor + 100)"), ArmorReduction(100.f), 0.5f);
	TestEqual(TEXT("Armor: diminishing returns"), ArmorReduction(300.f), 0.75f);
	TestEqual(TEXT("Armor: negative armor reduces nothing"), ArmorReduction(-50.f), 0.f);
	return true;
}

#endif
