// Tests for the arrival of a summoned enemy that lunges (AEnemyLunger): it rises for ArriveTime, neither moves nor attacks
// meanwhile but takes damage; only the summoned do it, one that spawns on its own is ready at once.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyRitualAbility.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/Types/EnemyLunger.h"
#include "Enemies/Types/EnemySummoner.h"
#include "GameFramework/Character.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/TestEnemies.h"

namespace EnemiesLungerArrivesTest
{
	template <class TActor>
	TActor* Spawn(const ShootingTest::FWorldFixture& F, UClass* Class, const FVector& Location)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		return F.World->SpawnActor<TActor>(Class, Location, FRotator::ZeroRotator, Params);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesLungerArrivesTest, "TypicalShooter.Enemies.Types.Lunger.Arrives", ShootingTest::Flags)
bool FEnemiesLungerArrivesTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesLungerArrivesTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemyLunger* Lunger = Spawn<AEnemyLunger>(F, ATestEnemyLunger::StaticClass(), FVector(0.f, 0.f, 60.f));
	ACharacter* Target = Spawn<ACharacter>(F, ACharacter::StaticClass(), FVector(350.f, 0.f, 100.f));
	F.Tick(0.3f);
	TestTrue(TEXT("Not summoned: ready at once"), Lunger->GetMeleeState() == EEnemyMeleeState::Idle && Lunger->CanAttack(Target));

	Lunger->ArriveSummoned();
	TestEqual(TEXT("Summoned: arrives"), Lunger->GetMeleeState(), EEnemyMeleeState::Arrive);
	TestTrue(TEXT("The AI does not move it"), Lunger->IsAttackLocked());
	TestFalse(TEXT("Gets no attack token"), Lunger->CanAttack(Target));
	TestFalse(TEXT("Does not attack"), Lunger->GetAbilities()->Use(EnemyTags::Ability_Lunge, Target));
	F.Tick(Lunger->ArriveTime * 0.7f);
	TestEqual(TEXT("Still arriving"), Lunger->GetMeleeState(), EEnemyMeleeState::Arrive);
	const float Before = Lunger->GetHealth()->GetHealth();
	EnemiesTest::Hit(Lunger, 1.f);
	TestTrue(TEXT("Takes damage meanwhile"), Lunger->GetHealth()->GetHealth() < Before);

	F.Tick(Lunger->ArriveTime * 0.3f + 0.1f);
	TestEqual(TEXT("Arrived"), Lunger->GetMeleeState(), EEnemyMeleeState::Idle);
	TestFalse(TEXT("Free to move"), Lunger->IsAttackLocked());
	TestTrue(TEXT("Attacks"), Lunger->GetAbilities()->Use(EnemyTags::Ability_Lunge, Target));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesLungerOnlySummonedArriveTest, "TypicalShooter.Enemies.Types.Lunger.OnlySummonedArrive", ShootingTest::Flags)
bool FEnemiesLungerOnlySummonedArriveTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesLungerArrivesTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemySummoner* Summoner = Spawn<AEnemySummoner>(F, ATestEnemySummoner::StaticClass(), FVector(0.f, 0.f, 100.f));
	ACharacter* Target = Spawn<ACharacter>(F, ACharacter::StaticClass(), FVector(1500.f, 0.f, 100.f));
	TArray<AEnemyLunger*> Lungers;
	Summoner->GetSummonedDelegate().AddLambda([&Lungers](AEnemyCharacter*, AEnemyCharacter* Minion) { Lungers.Add(Cast<AEnemyLunger>(Minion)); });
	F.Tick(0.3f);
	TestEnemies::Ability<UEnemyRitualAbility>(*Summoner, EnemyTags::Ability_Ritual)->MinionClass = EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Scavenger);
	Summoner->GetAbilities()->Use(EnemyTags::Ability_Ritual, Target);
	F.Tick(TestEnemies::Ability<UEnemyRitualAbility>(*Summoner, EnemyTags::Ability_Ritual)->RitualTime + 0.1f);
	if (!TestTrue(TEXT("Lungers came"), !Lungers.IsEmpty() && !Lungers.Contains(nullptr)))
	{
		return false;
	}
	for (const AEnemyLunger* Lunger : Lungers)
	{
		TestTrue(TEXT("Its arrival takes time"), Lunger->ArriveTime > 0.f);
		TestEqual(TEXT("The summoned one arrives"), Lunger->GetMeleeState(), EEnemyMeleeState::Arrive);
	}

	const AEnemyLunger* Alone = Spawn<AEnemyLunger>(F, Lungers[0]->GetClass(), FVector(-900.f, 0.f, 60.f));
	F.Tick(0.1f);
	TestEqual(TEXT("The same type spawned on its own is ready"), Alone->GetMeleeState(), EEnemyMeleeState::Idle);
	return true;
}

#endif
