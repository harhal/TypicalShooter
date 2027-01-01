// Tests for AEnemyWaveSpawner: waves after a delay, the next one when the current one is dead, looping, spawn points.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Enemies/EnemyDirectorSubsystem.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/TestEnemies.h"

namespace EnemiesSpawnerTest
{
	FEnemyWave Wave(const int32 Count)
	{
		FEnemyWave Wave;
		Wave.Enemies.Add({ ATestEnemy::StaticClass(), Count });
		return Wave;
	}

	/** Spawner at (2000, 0) with the given wave sizes, 1 s before the first wave and between waves. */
	AEnemyWaveSpawner* SpawnSpawner(const ShootingTest::FWorldFixture& F, const TArray<int32>& WaveSizes, const TArray<AActor*>& Points = {})
	{
		AEnemyWaveSpawner* Spawner = F.World->SpawnActorDeferred<AEnemyWaveSpawner>(
			AEnemyWaveSpawner::StaticClass(), FTransform(FVector(2000.f, 0.f, 0.f)));
		Spawner->Waves.Reset();
		for (const int32 Size : WaveSizes)
		{
			Spawner->Waves.Add(Wave(Size));
		}
		Spawner->FirstWaveDelay = 1.f;
		Spawner->WaveDelay = 1.f;
		Spawner->SpawnRadius = 400.f;
		Spawner->SpawnPoints = Points;
		Spawner->FinishSpawning(FTransform(FVector(2000.f, 0.f, 0.f)));
		return Spawner;
	}

	TArray<AEnemyCharacter*> Enemies(const ShootingTest::FWorldFixture& F)
	{
		return F.World->GetSubsystem<UEnemyDirectorSubsystem>()->GetEnemies();
	}

	void KillAll(const ShootingTest::FWorldFixture& F)
	{
		for (AEnemyCharacter* Enemy : Enemies(F))
		{
			EnemiesTest::Hit(Enemy, 10000.f);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesSpawnerClearTest, "TypicalShooter.Enemies.Spawner.AvoidsLevelGeometry", ShootingTest::Flags)
bool FEnemiesSpawnerClearTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesSpawnerTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	// A thick block covers the half of the spawn circle with X > 2000 (seen on Lvl_FirstPerson: the circle reached into
	// the back wall and an enemy was born stuck in it).
	AActor* Block = F.World->SpawnActor<AActor>();
	UBoxComponent* Box = NewObject<UBoxComponent>(Block);
	Box->SetBoxExtent(FVector(500.f, 1000.f, 300.f));
	Box->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Block->SetRootComponent(Box);
	Box->RegisterComponent();
	Box->SetWorldLocation(FVector(2500.f, 0.f, 300.f));

	SpawnSpawner(F, { 20 });
	F.Tick(1.1f);
	const TArray<AEnemyCharacter*> Spawned = Enemies(F);
	TestEqual(TEXT("The whole wave spawned"), Spawned.Num(), 20);
	int32 Stuck = 0;
	for (const AEnemyCharacter* Enemy : Spawned)
	{
		const UCapsuleComponent* Capsule = Enemy->GetCapsuleComponent();
		const FCollisionShape Shape = FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius() - 2.f, Capsule->GetScaledCapsuleHalfHeight() - 2.f);
		FCollisionQueryParams Params(SCENE_QUERY_STAT(SpawnerClearTest), false, Enemy);
		Stuck += F.World->OverlapAnyTestByObjectType(Enemy->GetActorLocation(), FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic), Shape, Params) ? 1 : 0;
	}
	TestEqual(TEXT("Nobody spawned inside the block"), Stuck, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesSpawnerPawnsTest, "TypicalShooter.Enemies.Spawner.AvoidsOtherPawns", ShootingTest::Flags)
bool FEnemiesSpawnerPawnsTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesSpawnerTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	// A big pawn-type body covers the half of the spawn circle with X > 2000: a point taken by another pawn is not free
	// either (the engine would push the enemy aside, out of the spawn radius).
	AActor* Body = F.World->SpawnActor<AActor>();
	UBoxComponent* Box = NewObject<UBoxComponent>(Body);
	Box->SetBoxExtent(FVector(500.f, 1000.f, 300.f));
	Box->SetCollisionProfileName(TEXT("Pawn"));
	Body->SetRootComponent(Box);
	Box->RegisterComponent();
	Box->SetWorldLocation(FVector(2500.f, 0.f, 300.f));

	SpawnSpawner(F, { 4 });
	for (int32 WaveNumber = 0; WaveNumber < 10; ++WaveNumber) // random points: one wave may be lucky
	{
		F.Tick(1.1f);
		const TArray<AEnemyCharacter*> Spawned = Enemies(F);
		TestEqual(TEXT("The whole wave spawned"), Spawned.Num(), 4);
		for (const AEnemyCharacter* Enemy : Spawned)
		{
			const FVector Location = Enemy->GetActorLocation();
			TestTrue(FString::Printf(TEXT("%s is on the free half"), *Location.ToCompactString()), Location.X < 2000.0);
			TestTrue(FString::Printf(TEXT("%s is within the radius"), *Location.ToCompactString()),
				FVector::Dist2D(Location, FVector(2000.f, 0.f, 0.f)) <= 400.0 + 1.0);
		}
		KillAll(F);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesSpawnerFirstWaveTest, "TypicalShooter.Enemies.Spawner.FirstWaveAfterDelay", ShootingTest::Flags)
bool FEnemiesSpawnerFirstWaveTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesSpawnerTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	const AEnemyWaveSpawner* Spawner = SpawnSpawner(F, { 2, 3 });

	F.Tick(0.5f);
	TestEqual(TEXT("Nothing before the first wave delay"), Enemies(F).Num(), 0);
	F.Tick(0.7f);
	TestEqual(TEXT("First wave spawned"), Enemies(F).Num(), 2);
	TestEqual(TEXT("Wave index"), Spawner->GetWaveIndex(), 0);
	TestEqual(TEXT("Alive count"), Spawner->GetAliveCount(), 2);
	for (const AEnemyCharacter* Enemy : Enemies(F))
	{
		TestTrue(TEXT("Spawned within the radius around the spawner"), FVector::Dist2D(Enemy->GetActorLocation(), Spawner->GetActorLocation()) <= 400.0 + 1.0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesSpawnerNextWaveTest, "TypicalShooter.Enemies.Spawner.NextWaveWhenAllDead", ShootingTest::Flags)
bool FEnemiesSpawnerNextWaveTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesSpawnerTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	const AEnemyWaveSpawner* Spawner = SpawnSpawner(F, { 2, 3 });
	F.Tick(1.2f);
	if (Enemies(F).Num() != 2)
	{
		AddError(TEXT("The first wave did not spawn"));
		return false;
	}

	EnemiesTest::WaitUntilAppeared(F);
	EnemiesTest::Hit(Enemies(F)[0], 10000.f);
	F.Tick(2.f);
	TestEqual(TEXT("No new wave while one enemy lives"), Spawner->GetWaveIndex(), 0);
	TestEqual(TEXT("One left"), Spawner->GetAliveCount(), 1);

	KillAll(F);
	F.Tick(0.5f);
	TestEqual(TEXT("Waits the wave delay"), Enemies(F).Num(), 0);
	F.Tick(0.7f);
	TestEqual(TEXT("Second wave"), Spawner->GetWaveIndex(), 1);
	TestEqual(TEXT("Second wave size"), Enemies(F).Num(), 3);

	EnemiesTest::WaitUntilAppeared(F);
	KillAll(F);
	F.Tick(1.2f);
	TestEqual(TEXT("After the last wave the list repeats"), Spawner->GetWaveIndex(), 0);
	TestEqual(TEXT("First wave size again"), Enemies(F).Num(), 2);
	TestEqual(TEXT("Waves started in total"), Spawner->GetWavesStarted(), 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesSpawnerDisabledTest, "TypicalShooter.Enemies.Spawner.DisabledByConsoleVariable", ShootingTest::Flags)
bool FEnemiesSpawnerDisabledTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesSpawnerTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemyWaveSpawner::SetWavesEnabled(false);
	SpawnSpawner(F, { 2 });
	AEnemyWaveSpawner::SetWavesEnabled(true);
	F.Tick(2.f);
	TestEqual(TEXT("A spawner that began play with waves disabled spawns nothing"), Enemies(F).Num(), 0);
	TestTrue(TEXT("Enabled again"), AEnemyWaveSpawner::AreWavesEnabled());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesSpawnerPointsTest, "TypicalShooter.Enemies.Spawner.UsesSpawnPoints", ShootingTest::Flags)
bool FEnemiesSpawnerPointsTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesSpawnerTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AActor* A = F.World->SpawnActor<AActor>();
	AActor* B = F.World->SpawnActor<AActor>();
	A->SetRootComponent(NewObject<USceneComponent>(A));
	B->SetRootComponent(NewObject<USceneComponent>(B));
	A->SetActorLocation(FVector(-1500.f, 1500.f, 0.f));
	B->SetActorLocation(FVector(-1500.f, -1500.f, 0.f));
	SpawnSpawner(F, { 2 }, { A, B });
	F.Tick(1.2f);

	for (const AEnemyCharacter* Enemy : Enemies(F))
	{
		const double ToPoint = FMath::Min(FVector::Dist2D(Enemy->GetActorLocation(), A->GetActorLocation()),
			FVector::Dist2D(Enemy->GetActorLocation(), B->GetActorLocation()));
		TestTrue(TEXT("Spawned at one of the spawn points"), ToPoint < 50.0);
	}
	TestEqual(TEXT("Both spawned"), Enemies(F).Num(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesSpawnerClearedTest, "TypicalShooter.Enemies.Spawner.ClearedWithoutLoop", ShootingTest::Flags)
bool FEnemiesSpawnerClearedTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesSpawnerTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemyWaveSpawner* Spawner = F.World->SpawnActorDeferred<AEnemyWaveSpawner>(AEnemyWaveSpawner::StaticClass(), FTransform(FVector(2000.f, 0.f, 0.f)));
	Spawner->Waves = { Wave(2), Wave(1) };
	Spawner->FirstWaveDelay = 1.f;
	Spawner->WaveDelay = 1.f;
	Spawner->SpawnRadius = 400.f;
	Spawner->bLoopWaves = false;
	int32 Cleared = 0;
	Spawner->GetAllWavesClearedDelegate().AddLambda([&Cleared] { ++Cleared; });
	Spawner->FinishSpawning(FTransform(FVector(2000.f, 0.f, 0.f)));

	F.Tick(1.2f);
	EnemiesTest::WaitUntilAppeared(F);
	KillAll(F);
	F.Tick(1.2f);
	TestEqual(TEXT("Second wave"), Enemies(F).Num(), 1);
	TestFalse(TEXT("Not cleared while the last wave lives"), Spawner->IsCleared());
	EnemiesTest::WaitUntilAppeared(F);
	KillAll(F);
	TestEqual(TEXT("Cleared right when the last wave died"), Cleared, 1);
	TestTrue(TEXT("IsCleared"), Spawner->IsCleared());
	F.Tick(3.f);
	TestEqual(TEXT("No more waves"), Enemies(F).Num(), 0);
	TestEqual(TEXT("Waves started"), Spawner->GetWavesStarted(), 2);
	TestEqual(TEXT("Cleared once"), Cleared, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesSpawnerNoWavesTest, "TypicalShooter.Enemies.Spawner.NoWavesClearAfterDelay", ShootingTest::Flags)
bool FEnemiesSpawnerNoWavesTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesSpawnerTest;
	const ShootingTest::FWorldFixture F(true);
	AEnemyWaveSpawner* Spawner = F.World->SpawnActorDeferred<AEnemyWaveSpawner>(AEnemyWaveSpawner::StaticClass(), FTransform::Identity);
	Spawner->Waves.Reset();
	Spawner->FirstWaveDelay = 1.f;
	Spawner->bLoopWaves = false;
	Spawner->FinishSpawning(FTransform::Identity);
	TestFalse(TEXT("Not cleared at once (listeners can still bind)"), Spawner->IsCleared());
	F.Tick(1.2f);
	TestTrue(TEXT("A spawner without waves is cleared after the first wave delay"), Spawner->IsCleared());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesSpawnerLocationsTest, "TypicalShooter.Enemies.Spawner.UsesSpawnLocations", ShootingTest::Flags)
bool FEnemiesSpawnerLocationsTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesSpawnerTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	const TArray<FVector> Locations = { FVector(-1500.f, 1500.f, 0.f), FVector(-1500.f, -1500.f, 0.f) };
	AEnemyWaveSpawner* Spawner = F.World->SpawnActorDeferred<AEnemyWaveSpawner>(AEnemyWaveSpawner::StaticClass(), FTransform::Identity);
	Spawner->Waves = { Wave(4) };
	Spawner->FirstWaveDelay = 1.f;
	Spawner->SpawnRadius = 200.f;
	Spawner->SpawnLocations = Locations;
	Spawner->FinishSpawning(FTransform::Identity);
	F.Tick(1.2f);

	TestEqual(TEXT("All spawned"), Enemies(F).Num(), 4);
	int32 AtFirst = 0;
	for (const AEnemyCharacter* Enemy : Enemies(F))
	{
		const double ToFirst = FVector::Dist2D(Enemy->GetActorLocation(), Locations[0]);
		const double ToSecond = FVector::Dist2D(Enemy->GetActorLocation(), Locations[1]);
		TestTrue(TEXT("Spawned within the radius of a spawn location"), FMath::Min(ToFirst, ToSecond) <= 200.0 + 1.0);
		AtFirst += ToFirst < ToSecond ? 1 : 0;
	}
	TestEqual(TEXT("Locations are used in turn"), AtFirst, 2);
	return true;
}

#endif
