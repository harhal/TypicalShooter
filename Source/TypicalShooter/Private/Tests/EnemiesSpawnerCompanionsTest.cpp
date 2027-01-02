// Companions of a wave (BloodAndLeech R10a): enemies that do not fight in the group come with it, nobody waits for their death.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/EnemyDirectorSubsystem.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "EngineUtils.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/TestEnemies.h"
#include "Tests/TestLeech.h"

namespace EnemiesSpawnerCompanionsTest
{
	FEnemyWave Wave(const int32 Fighters, const int32 Companions, const int32 MaxAlive = 0)
	{
		FEnemyWave Wave;
		Wave.Enemies.Add({ATestEnemy::StaticClass(), Fighters});
		Wave.Enemies.Add({ATestEnemyLeech::StaticClass(), Companions, MaxAlive, nullptr, true});
		return Wave;
	}

	/** At (2000, 0), a second before every wave, no loop. */
	AEnemyWaveSpawner* SpawnSpawner(const ShootingTest::FWorldFixture& F, const TArray<FEnemyWave>& Waves)
	{
		const FTransform Transform(FVector(2000.f, 0.f, 0.f));
		AEnemyWaveSpawner* Spawner = F.World->SpawnActorDeferred<AEnemyWaveSpawner>(AEnemyWaveSpawner::StaticClass(), Transform);
		Spawner->Waves = Waves;
		Spawner->FirstWaveDelay = 1.f;
		Spawner->WaveDelay = 1.f;
		Spawner->SpawnRadius = 400.f;
		Spawner->bLoopWaves = false;
		Spawner->FinishSpawning(Transform);
		return Spawner;
	}

	int32 CountLeeches(const ShootingTest::FWorldFixture& F)
	{
		int32 Count = 0;
		for (TActorIterator<ATestEnemyLeech> It(F.World); It; ++It)
		{
			Count += It->IsDead() ? 0 : 1;
		}
		return Count;
	}

	int32 CountFighters(const ShootingTest::FWorldFixture& F)
	{
		return F.World->GetSubsystem<UEnemyDirectorSubsystem>()->GetEnemies().Num();
	}

	void KillFighters(const ShootingTest::FWorldFixture& F)
	{
		EnemiesTest::WaitUntilAppeared(F);
		for (AEnemyCharacter* Enemy : F.World->GetSubsystem<UEnemyDirectorSubsystem>()->GetEnemies())
		{
			EnemiesTest::Hit(Enemy, 10000.f);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesSpawnerCompanionsWaitTest, "TypicalShooter.Enemies.Spawner.Companions.NobodyWaitsForThem", ShootingTest::Flags)
bool FEnemiesSpawnerCompanionsWaitTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesSpawnerCompanionsTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	const AEnemyWaveSpawner* Spawner = SpawnSpawner(F, {Wave(2, 1), Wave(1, 1)});
	F.Tick(1.2f);
	TestEqual(TEXT("The fighters came"), CountFighters(F), 2);
	TestEqual(TEXT("And the companion"), CountLeeches(F), 1);
	TestEqual(TEXT("Only fighters hold the wave"), Spawner->GetAliveCount(), 2);

	KillFighters(F);
	F.Tick(1.2f);
	TestEqual(TEXT("The next wave comes"), Spawner->GetWaveIndex(), 1);
	TestEqual(TEXT("The old companion goes on beside the new one"), CountLeeches(F), 2);

	KillFighters(F);
	TestTrue(TEXT("Cleared with companions about"), Spawner->IsCleared());
	TestEqual(TEXT("They stay"), CountLeeches(F), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesSpawnerCompanionsDeathTest, "TypicalShooter.Enemies.Spawner.Companions.TheirDeathEndsNoWave", ShootingTest::Flags)
bool FEnemiesSpawnerCompanionsDeathTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesSpawnerCompanionsTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	const AEnemyWaveSpawner* Spawner = SpawnSpawner(F, {Wave(1, 1), Wave(1, 0)});
	F.Tick(1.2f);
	EnemiesTest::WaitUntilAppeared(F);
	for (TActorIterator<ATestEnemyLeech> It(F.World); It; ++It)
	{
		EnemiesTest::Hit(*It, 10000.f);
	}
	F.Tick(2.f);
	TestEqual(TEXT("The companion is dead"), CountLeeches(F), 0);
	TestEqual(TEXT("The wave goes on"), Spawner->GetWaveIndex(), 0);
	TestEqual(TEXT("Its fighter lives"), Spawner->GetAliveCount(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesSpawnerCompanionsLimitTest, "TypicalShooter.Enemies.Spawner.Companions.LimitAliveAtOnce", ShootingTest::Flags)
bool FEnemiesSpawnerCompanionsLimitTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesSpawnerCompanionsTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	SpawnSpawner(F, {Wave(1, 2, 3), Wave(1, 2, 3)}); // the whole level's limit
	F.Tick(1.2f);
	TestEqual(TEXT("Below the limit all come"), CountLeeches(F), 2);
	KillFighters(F);
	F.Tick(1.2f);
	TestEqual(TEXT("The second wave fills up to the limit"), CountLeeches(F), 3);

	// Left by another fight: they count as well.
	SpawnSpawner(F, {Wave(1, 2, 3)});
	F.Tick(1.2f);
	TestEqual(TEXT("The limit is the level's, not the spawner's"), CountLeeches(F), 3);
	TestEqual(TEXT("Fighters come anyway"), CountFighters(F), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesSpawnerCompanionsInsteadTest, "TypicalShooter.Enemies.Spawner.Companions.AnotherComesInstead", ShootingTest::Flags)
bool FEnemiesSpawnerCompanionsInsteadTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesSpawnerCompanionsTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	FEnemyWave Mixed;
	Mixed.Enemies.Add({ATestEnemyLeech::StaticClass(), 3, 2, ATestEnemy::StaticClass()});
	const AEnemyWaveSpawner* Spawner = SpawnSpawner(F, {Mixed, Mixed});
	F.Tick(1.2f);
	TestEqual(TEXT("Up to the limit"), CountLeeches(F), 2);
	TestEqual(TEXT("A fighter has the third's place"), Spawner->GetAliveCount(), 1);
	KillFighters(F);
	F.Tick(1.2f);
	TestEqual(TEXT("They do not pile up over the waves"), CountLeeches(F), 2);
	TestEqual(TEXT("Fighters have all three places"), Spawner->GetAliveCount(), 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesSpawnerCompanionsArenasTest, "TypicalShooter.Enemies.Spawner.Companions.LimitOfEachArena", ShootingTest::Flags)
bool FEnemiesSpawnerCompanionsArenasTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesSpawnerCompanionsTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	FEnemyWave Mixed;
	Mixed.Enemies.Add({ATestEnemyLeech::StaticClass(), 3, 2, ATestEnemy::StaticClass()});
	const AEnemyWaveSpawner* First = SpawnSpawner(F, {Mixed});
	F.Tick(1.2f);
	TestEqual(TEXT("Two in the first arena"), CountLeeches(F), 2);
	TestEqual(TEXT("... another enemy has the third's place"), First->GetAliveCount(), 1);

	const AEnemyWaveSpawner* Second = SpawnSpawner(F, {Mixed, Mixed});
	F.Tick(1.2f);
	TestEqual(TEXT("Those left behind do not stop the other arena's"), CountLeeches(F), 4);
	TestEqual(TEXT("... its third place goes to another enemy too"), Second->GetAliveCount(), 1);

	KillFighters(F);
	F.Tick(1.2f);
	TestEqual(TEXT("The next wave there brings no more"), CountLeeches(F), 4);
	TestEqual(TEXT("... but three others"), Second->GetAliveCount(), 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesSpawnerCompanionsAloneTest, "TypicalShooter.Enemies.Spawner.Companions.AloneTheWaveEnds", ShootingTest::Flags)
bool FEnemiesSpawnerCompanionsAloneTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesSpawnerCompanionsTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	FEnemyWave Alone;
	Alone.Enemies.Add({ATestEnemyLeech::StaticClass(), 1, 2});
	const AEnemyWaveSpawner* Spawner = SpawnSpawner(F, {Alone, Wave(1, 0), Alone});
	F.Tick(1.2f);
	TestEqual(TEXT("It came alone"), CountLeeches(F), 1);
	F.Tick(1.2f);
	TestEqual(TEXT("The next wave comes without a fight"), Spawner->GetWaveIndex(), 1);
	KillFighters(F);
	F.Tick(1.2f);
	TestTrue(TEXT("The last wave of companions alone is over at once"), Spawner->IsCleared());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesSpawnerCompanionsGoTest, "TypicalShooter.Enemies.Spawner.Companions.GoWithTheSpawner", ShootingTest::Flags)
bool FEnemiesSpawnerCompanionsGoTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesSpawnerCompanionsTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemyWaveSpawner* Spawner = SpawnSpawner(F, {Wave(1, 1)});
	F.Tick(1.2f);
	TestEqual(TEXT("It came"), CountLeeches(F), 1);
	KillFighters(F);
	Spawner->Destroy();
	TestEqual(TEXT("A destroyed spawner takes it along, cleared or not"), CountLeeches(F), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesSpawnerCompanionsArenaTest, "TypicalShooter.Enemies.Spawner.Companions.StayInAClearedArena", ShootingTest::Flags)
bool FEnemiesSpawnerCompanionsArenaTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesSpawnerCompanionsTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	const FLevelRoomGeometry Geometry{800.f, 600.f};
	const FTransform Transform(Geometry.GetCellLocation(FLevelCell(0, 0, 0)));
	ALevelArena* Arena = F.World->SpawnActorDeferred<ALevelArena>(ALevelArena::StaticClass(), Transform);
	Arena->Cells = {FLevelCell(0, 0, 0)};
	Arena->Geometry = Geometry;
	Arena->SpawnPoints = {Transform};
	Arena->FirstWaveDelay = 0.1f;
	Arena->FinishSpawning(Transform);

	Arena->StartFight({Wave(1, 1)});
	F.Tick(0.5f);
	TestEqual(TEXT("It came"), CountLeeches(F), 1);
	KillFighters(F);
	F.Tick(0.5f);
	TestTrue(TEXT("The arena is cleared and opens"), Arena->IsCleared());
	TestEqual(TEXT("The companion goes on"), CountLeeches(F), 1);

	// A second fight here (a puzzle's follow-up): the one left from the first has its place in the arena's limit.
	FEnemyWave Mixed;
	Mixed.Enemies.Add({ATestEnemyLeech::StaticClass(), 3, 2, ATestEnemy::StaticClass()});
	Arena->StartFight({Mixed});
	F.Tick(0.5f);
	TestEqual(TEXT("One more fills the arena's limit"), CountLeeches(F), 2);
	TestEqual(TEXT("Others have the other places"), CountFighters(F), 2);

	Arena->Destroy();
	TestEqual(TEXT("It goes with the arena (a level being rebuilt)"), CountLeeches(F), 0);
	return true;
}

#endif
