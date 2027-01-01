// Tests for the arrival of a summoned cyber dog (robo hound body R9): it rises for ArriveTime, neither moves nor attacks
// meanwhile but takes damage; only the summoner's dogs do it, one that spawns on its own is ready at once.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyRitualAbility.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/Types/EnemyCyberDog.h"
#include "Enemies/Types/EnemySummoner.h"
#include "GameFramework/Character.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/TestEnemies.h"

namespace EnemiesCyberDogArrivesTest
{
	template <class TActor>
	TActor* Spawn(const ShootingTest::FWorldFixture& F, UClass* Class, const FVector& Location)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		return F.World->SpawnActor<TActor>(Class, Location, FRotator::ZeroRotator, Params);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCyberDogArrivesTest, "TypicalShooter.Enemies.Types.CyberDog.Arrives", ShootingTest::Flags)
bool FEnemiesCyberDogArrivesTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCyberDogArrivesTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemyCyberDog* Dog = Spawn<AEnemyCyberDog>(F, ATestEnemyCyberDog::StaticClass(), FVector(0.f, 0.f, 60.f));
	ACharacter* Target = Spawn<ACharacter>(F, ACharacter::StaticClass(), FVector(350.f, 0.f, 100.f));
	F.Tick(0.3f);
	TestTrue(TEXT("Not summoned: ready at once"), Dog->GetMeleeState() == EEnemyMeleeState::Idle && Dog->CanAttack(Target));

	Dog->ArriveSummoned();
	TestEqual(TEXT("Summoned: arrives"), Dog->GetMeleeState(), EEnemyMeleeState::Arrive);
	TestTrue(TEXT("The AI does not move it"), Dog->IsAttackLocked());
	TestFalse(TEXT("Gets no attack token"), Dog->CanAttack(Target));
	TestFalse(TEXT("Does not attack"), Dog->GetAbilities()->Use(EnemyTags::Ability_Lunge, Target));
	F.Tick(Dog->ArriveTime * 0.7f);
	TestEqual(TEXT("Still arriving"), Dog->GetMeleeState(), EEnemyMeleeState::Arrive);
	const float Before = Dog->GetHealth()->GetHealth();
	EnemiesTest::Hit(Dog, 1.f);
	TestTrue(TEXT("Takes damage meanwhile"), Dog->GetHealth()->GetHealth() < Before);

	F.Tick(Dog->ArriveTime * 0.3f + 0.1f);
	TestEqual(TEXT("Arrived"), Dog->GetMeleeState(), EEnemyMeleeState::Idle);
	TestFalse(TEXT("Free to move"), Dog->IsAttackLocked());
	TestTrue(TEXT("Attacks"), Dog->GetAbilities()->Use(EnemyTags::Ability_Lunge, Target));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCyberDogOnlySummonedArriveTest, "TypicalShooter.Enemies.Types.CyberDog.OnlySummonedArrive", ShootingTest::Flags)
bool FEnemiesCyberDogOnlySummonedArriveTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCyberDogArrivesTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemySummoner* Summoner = Spawn<AEnemySummoner>(F, ATestEnemySummoner::StaticClass(), FVector(0.f, 0.f, 100.f));
	ACharacter* Target = Spawn<ACharacter>(F, ACharacter::StaticClass(), FVector(1500.f, 0.f, 100.f));
	TArray<AEnemyCyberDog*> Dogs;
	Summoner->GetSummonedDelegate().AddLambda([&Dogs](AEnemyCharacter*, AEnemyCharacter* Minion) { Dogs.Add(Cast<AEnemyCyberDog>(Minion)); });
	F.Tick(0.3f);
	TestEnemies::Ability<UEnemyRitualAbility>(*Summoner, EnemyTags::Ability_Ritual)->MinionClass = EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::CyberDog);
	Summoner->GetAbilities()->Use(EnemyTags::Ability_Ritual, Target);
	F.Tick(TestEnemies::Ability<UEnemyRitualAbility>(*Summoner, EnemyTags::Ability_Ritual)->RitualTime + 0.1f);
	if (!TestTrue(TEXT("Dogs came"), !Dogs.IsEmpty() && !Dogs.Contains(nullptr)))
	{
		return false;
	}
	for (const AEnemyCyberDog* Dog : Dogs)
	{
		TestTrue(TEXT("Its arrival takes time"), Dog->ArriveTime > 0.f);
		TestEqual(TEXT("A summoned dog arrives"), Dog->GetMeleeState(), EEnemyMeleeState::Arrive);
	}

	const AEnemyCyberDog* Alone = Spawn<AEnemyCyberDog>(F, Dogs[0]->GetClass(), FVector(-900.f, 0.f, 60.f));
	F.Tick(0.1f);
	TestEqual(TEXT("The same dog spawned on its own is ready"), Alone->GetMeleeState(), EEnemyMeleeState::Idle);
	return true;
}

#endif
