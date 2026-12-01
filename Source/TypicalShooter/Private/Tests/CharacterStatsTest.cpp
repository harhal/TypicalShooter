// Character stats (receiver abilities R6, R7): one GAS attribute per stat, all zero by default, bonuses stack; the
// formulas that turn a receiver's base value and a stat into the final value. Bare game world, no PIE.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"
#include "Stats/CharacterStats.h"
#include "Stats/CharacterStatsAttributeSet.h"
#include "Tests/ShootingTestFixture.h"
#include "TypicalShooterCharacter.h"

namespace CharacterStatsTest
{
	UAbilitySystemComponent* SpawnAsc(const ShootingTest::FWorldFixture& F)
	{
		UAbilitySystemComponent* Asc = F.SpawnWithComponent<UAbilitySystemComponent>();
		AActor* Actor = Asc->GetOwner();
		Asc->InitAbilityActorInfo(Actor, Actor);
		Asc->AddSpawnedAttribute(NewObject<UCharacterStatsAttributeSet>(Actor));
		return Asc;
	}

	/** Infinite effect adding Value to Stat. */
	void AddBonus(UAbilitySystemComponent* Asc, const ECharacterStat Stat, const float Value)
	{
		UGameplayEffect* Effect = NewObject<UGameplayEffect>(GetTransientPackage());
		Effect->DurationPolicy = EGameplayEffectDurationType::Infinite;
		FGameplayModifierInfo Modifier;
		Modifier.Attribute = UCharacterStatsAttributeSet::GetAttribute(Stat);
		Modifier.ModifierOp = EGameplayModOp::Additive;
		Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(Value));
		Effect->Modifiers.Add(Modifier);
		Asc->ApplyGameplayEffectToSelf(Effect, 1.f, Asc->MakeEffectContext());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCharacterStatsAttributesTest, "TypicalShooter.Stats.Attributes", ShootingTest::Flags)
bool FCharacterStatsAttributesTest::RunTest(const FString& Parameters)
{
	using namespace CharacterStatsTest;
	const ShootingTest::FWorldFixture F;
	UAbilitySystemComponent* Asc = SpawnAsc(F);

	TSet<FGameplayAttribute> Seen;
	for (int32 Index = 0; Index < static_cast<int32>(ECharacterStat::Count); ++Index)
	{
		const ECharacterStat Stat = static_cast<ECharacterStat>(Index);
		const FGameplayAttribute Attribute = UCharacterStatsAttributeSet::GetAttribute(Stat);
		if (TestTrue(FString::Printf(TEXT("Stat %d has an attribute (R6)"), Index), Attribute.IsValid()))
		{
			TestFalse(TEXT("... of its own"), Seen.Contains(Attribute));
			Seen.Add(Attribute);
			TestEqual(TEXT("... zero by default"), CharacterStats::Get(*Asc, Stat), 0.f);
		}
	}
	TestFalse(TEXT("Count has no attribute"), UCharacterStatsAttributeSet::GetAttribute(ECharacterStat::Count).IsValid());

	AddBonus(Asc, ECharacterStat::WeaponDamage, 15.f);
	AddBonus(Asc, ECharacterStat::WeaponDamage, 10.f);
	TestEqual(TEXT("Bonuses stack (R7)"), CharacterStats::Get(*Asc, ECharacterStat::WeaponDamage), 25.f);
	TestEqual(TEXT("Other stats are untouched"), CharacterStats::Get(*Asc, ECharacterStat::GrenadeDamage), 0.f);


	UAbilitySystemComponent* NoSet = F.SpawnWithComponent<UAbilitySystemComponent>();
	TestEqual(TEXT("Without the set a stat reads 0 (enemies)"), CharacterStats::Get(*NoSet, ECharacterStat::WeaponDamage), 0.f);

	TestNotNull(TEXT("The player character has the stats set"),
		Cast<UCharacterStatsAttributeSet>(GetMutableDefault<ATypicalShooterCharacter>()->GetDefaultSubobjectByName(TEXT("Character Stats"))));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCharacterStatsFormulasTest, "TypicalShooter.Stats.Formulas", ShootingTest::Flags)
bool FCharacterStatsFormulasTest::RunTest(const FString& Parameters)
{
	using namespace CharacterStats;
	TestEqual(TEXT("Scale: base x (1 + bonus) (R7)"), Scale(10.f, 15.f), 11.5f);
	TestEqual(TEXT("Scale: no bonus keeps the base"), Scale(10.f, 0.f), 10.f);
	TestEqual(TEXT("Scale never goes below zero"), Scale(10.f, -150.f), 0.f);

	TestEqual(TEXT("Divide: base / (1 + bonus) (R7)"), Divide(0.12f, 20.f), 0.1f);
	TestEqual(TEXT("Divide: no bonus keeps the base"), Divide(0.12f, 0.f), 0.12f);

	TestEqual(TEXT("Cooldown: base x (1 - bonus) (R7)"), Cooldown(10.f, 30.f), 7.f);
	TestEqual(TEXT("Cooldown is never below 20 % of the base"), Cooldown(10.f, 95.f), 2.f);
	TestEqual(TEXT("Cooldown: a negative bonus lengthens it"), Cooldown(10.f, -50.f), 15.f);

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
