// When a service robot attacks and when it works (ServiceRobots R7-R9, R12).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "Enemies/EnemyDirectorSubsystem.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "EngineUtils.h"
#include "Enemies/ServiceRobots/ServiceRobotAlert.h"
#include "Enemies/ServiceRobots/ServiceRobotSettings.h"
#include "Shooting/GasDamageReceiverComponent.h"
#include "Shooting/ShotDamage.h"
#include "Tests/ScavengerTestFixture.h"
#include "Tests/TestEnemies.h"

namespace ServiceRobotAlertTest
{
	/** ATestEnemy is the only guard. */
	struct FAlertScene : ScavengerTest::FScene
	{
		const TGuardValue<TArray<TSoftClassPtr<AEnemyCharacter>>> Guards{GetMutableDefault<UServiceRobotSettings>()->Guards, {ATestEnemy::StaticClass()}};
	};

	void Shoot(AEnemyCharacter& Robot, AActor* By)
	{
		FShotDamage Damage;
		Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 1.f);
		Damage.Instigator = By;
		IShotDamageReceiver::FindOnActor(&Robot)->ReceiveShotDamage(Damage, FHitResult());
	}

	bool InGroup(const AEnemyCharacter& Enemy)
	{
		return Enemy.GetWorld()->GetSubsystem<UEnemyDirectorSubsystem>()->GetEnemies().Contains(&Enemy);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FServiceRobotAlertRulesTest, "TypicalShooter.ServiceRobots.Alert.Rules", ShootingTest::Flags)
bool FServiceRobotAlertRulesTest::RunTest(const FString& Parameters)
{
	using namespace ServiceRobotAlert;
	APawn* One = NewObject<APawn>();
	APawn* Two = NewObject<APawn>();
	TestNull(TEXT("No reason: works"), ChooseFoe({}, 10.f));
	TestTrue(TEXT("The guards know of a player"), ChooseFoe({One}, 10.f) == One);
	TestTrue(TEXT("A player shot it"), ChooseFoe({nullptr, Two, 9.f}, 10.f) == Two);
	TestTrue(TEXT("... who comes first"), ChooseFoe({One, Two, 9.f}, 10.f) == Two);
	TestNull(TEXT("It does not hold a grudge for ever"), ChooseFoe({nullptr, Two, 10.f}, 10.f));
	TestTrue(TEXT("... but the guards still know"), ChooseFoe({One, Two, 10.f}, 10.f) == One);
	TestNull(TEXT("In a station it is out of the game"), ChooseFoe({One, Two, 0.f, true}, 10.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FServiceRobotGuardTest, "TypicalShooter.ServiceRobots.Alert.GuardKnowsPlayer", ShootingTest::Flags)
bool FServiceRobotGuardTest::RunTest(const FString& Parameters)
{
	using namespace ServiceRobotAlertTest;
	const FAlertScene S;
	AEnemyScavenger& Robot = S.AddScavenger(FVector::ZeroVector, 2.f);
	ARecyclingStation& Station = S.AddStation(FVector(2000.0, 0.0, 0.0));
	ACharacter& Player = S.AddPlayer(FVector(0.0, 1500.0, 0.0));
	S.F.Tick(0.5f);
	TestTrue(TEXT("Nobody guards: a player does not matter"), !Robot.GetAlert()->IsAttacking() && Robot.ChooseTarget() == &Station);
	TestFalse(TEXT("... and it is not of the group"), InGroup(Robot));

	AEnemyCharacter* Guard = EnemiesTest::SpawnEnemy(S.F, FVector(0.0, -1000.0, 0.0));
	S.F.Tick(1.f);
	TestTrue(TEXT("A guard is after the player: so is the robot"), Robot.GetAlert()->IsAttacking() && Robot.ChooseTarget() == &Player);
	TestTrue(TEXT("... in the group, with the tag for its tree"), InGroup(Robot) && Robot.GetAbilitySystemComponent()->HasMatchingGameplayTag(EnemyTags::State_Hostile));
	TestFalse(TEXT("The station is free for others"), Robot.GetService()->HasClaimed(&Station));

	EnemiesTest::Hit(Guard, 100000.f);
	S.F.Tick(1.f);
	TestTrue(TEXT("The guard is dead: back to work"), !Robot.GetAlert()->IsAttacking() && Robot.ChooseTarget() == &Station);
	TestTrue(TEXT("... out of the group"), !InGroup(Robot) && !Robot.GetAbilitySystemComponent()->HasMatchingGameplayTag(EnemyTags::State_Hostile));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FServiceRobotShotTest, "TypicalShooter.ServiceRobots.Alert.ShotAngersThoseNear", ShootingTest::Flags)
bool FServiceRobotShotTest::RunTest(const FString& Parameters)
{
	using namespace ServiceRobotAlertTest;
	const FAlertScene S;
	ACharacter& Player = S.AddPlayer(FVector(0.0, 1500.0, 0.0));
	AEnemyScavenger& Shot = S.AddScavenger(FVector::ZeroVector, 0.f);
	AEnemyScavenger& Near = S.AddScavenger(FVector(300.0, 0.0, 0.0), 0.f);
	AEnemyScavenger& Far = S.AddScavenger(FVector(900.0, 0.0, 0.0), 0.f);
	Shoot(Shot, &Near);
	S.F.Tick(0.2f);
	TestFalse(TEXT("Not a player's shot: nothing"), Shot.GetAlert()->IsAttacking());
	Shoot(Shot, &Player);
	S.F.Tick(0.2f);
	TestTrue(TEXT("It attacks the shooter"), Shot.ChooseTarget() == &Player);
	TestTrue(TEXT("... and so does the one next to it"), Near.ChooseTarget() == &Player);
	TestFalse(TEXT("Not the far one"), Far.GetAlert()->IsAttacking());
	S.F.Tick(5.f);
	TestFalse(TEXT("Later they calm down"), Shot.GetAlert()->IsAttacking() || Near.GetAlert()->IsAttacking());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FServiceRobotWaveTest, "TypicalShooter.ServiceRobots.Alert.WaveDoesNotWait", ShootingTest::Flags)
bool FServiceRobotWaveTest::RunTest(const FString& Parameters)
{
	const ServiceRobotAlertTest::FAlertScene S;
	AEnemyWaveSpawner* Spawner = S.F.World->SpawnActorDeferred<AEnemyWaveSpawner>(AEnemyWaveSpawner::StaticClass(), FTransform::Identity);
	FEnemyWave Wave;
	Wave.Enemies = {{ATestEnemy::StaticClass(), 1}, {ATestEnemyScavenger::StaticClass(), 2}};
	Spawner->Waves = {Wave};
	Spawner->bLoopWaves = false;
	Spawner->SpawnRadius = 600.f;
	Spawner->FinishSpawning(FTransform::Identity);
	TestEqual(TEXT("Only the guard counts"), Spawner->GetAliveCount(), 1);
	EnemiesTest::WaitUntilAppeared(S.F);
	for (TActorIterator<ATestEnemy> Guard(S.F.World); Guard; ++Guard)
	{
		EnemiesTest::Hit(*Guard, 100000.f);
	}
	TestTrue(TEXT("It is dead: the wave is over"), Spawner->IsCleared());
	TArray<TWeakObjectPtr<ATestEnemyScavenger>> Robots;
	for (TActorIterator<ATestEnemyScavenger> Robot(S.F.World); Robot; ++Robot)
	{
		Robots.Add(*Robot);
	}
	TestEqual(TEXT("The robots go on"), Robots.Num(), 2);
	Spawner->Destroy();
	TestFalse(TEXT("A rebuilt level takes them along"), Robots.ContainsByPredicate([](const TWeakObjectPtr<ATestEnemyScavenger>& Robot) { return Robot.IsValid() && IsValid(Robot.Get()); }));
	return true;
}

#endif
