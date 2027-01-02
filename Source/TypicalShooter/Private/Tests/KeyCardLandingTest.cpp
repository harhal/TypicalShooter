// Tests for the place a key card falls to (BossArena R7d, R7e): beside the boss on the arena's floor, clear of walls, covers, pits,
// other rooms and his remains; there is always one.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/BoxComponent.h"
#include "EnemiesTestFixture.h"
#include "KeyCardTestActors.h"
#include "LevelGen/KeyCardLanding.h"
#include "ShootingTestFixture.h"

namespace KeyCardLandingTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** One cell, 20 m across, of the arena on a wide floor; the boss's middle is a metre over its centre. */
	struct FLandingScene
	{
		ShootingTest::FWorldFixture Fixture{true};
		FKeyCardArena Arena;
		FKeyCardLandingSettings Settings = AKeyCardTestCard::MakeLanding();
		FVector Body = FVector(0.0, 0.0, 100.0);

		FLandingScene()
		{
			Arena.Geometry.TileSize = 2000.f;
			Arena.Geometry.LayerHeight = 600.f;
			Arena.Cells.Add(FLevelCell());
			Arena.SpawnPoints = {FVector(-500.0, 0.0, 0.0)};
		}

		void AddFloor() const { AddBox(FVector(0.0, 0.0, -10.0), FVector(5000.0, 5000.0, 10.0)); }

		void AddBox(const FVector& Middle, const FVector& Extent) const
		{
			AActor* Actor = Fixture.World->SpawnActor<AActor>();
			UBoxComponent* Box = NewObject<UBoxComponent>(Actor);
			Box->SetBoxExtent(Extent);
			Box->SetCollisionProfileName(TEXT("BlockAll"));
			Box->SetMobility(EComponentMobility::Static);
			Box->SetWorldLocation(Middle);
			Actor->SetRootComponent(Box);
			Box->RegisterComponent();
		}

		FVector Find(const FVector& Aside, const TArray<FVector>& KeepClear = {}) const
		{
			return KeyCardLanding::Find(*Fixture.World, Arena, Settings, Body, Body + Aside, KeepClear);
		}
	};

	const FVector Ahead(200.0, 0.0, 0.0);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKeyCardLandingOpenTest, "TypicalShooter.KeyCard.Landing.OpenFloor", KeyCardLandingTest::Flags)
bool FKeyCardLandingOpenTest::RunTest(const FString& Parameters)
{
	using namespace KeyCardLandingTest;
	FLandingScene Scene;
	Scene.AddFloor();
	TestTrue(TEXT("Free floor: where the boss's blueprint wants it"), Scene.Find(Ahead).Equals(FVector(200.0, 0.0, 0.0), 1.0));
	Scene.Body.Z = 300.0;
	TestTrue(TEXT("A boss in the air: on the floor under it"), Scene.Find(Ahead).Equals(FVector(200.0, 0.0, 0.0), 1.0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKeyCardLandingObstaclesTest, "TypicalShooter.KeyCard.Landing.Obstacles", KeyCardLandingTest::Flags)
bool FKeyCardLandingObstaclesTest::RunTest(const FString& Parameters)
{
	using namespace KeyCardLandingTest;
	{
		FLandingScene Scene;
		Scene.AddFloor();
		Scene.AddBox(FVector(150.0, 0.0, 300.0), FVector(10.0, 5000.0, 300.0));
		const FVector Place = Scene.Find(Ahead);
		TestTrue(TEXT("A wall on the way: on the boss's side, with room to it"), Place.X < 140.0 - Scene.Settings.Room && FMath::IsNearlyZero(Place.Z, 1.0));
	}
	{
		FLandingScene Scene;
		Scene.AddFloor();
		Scene.AddBox(FVector(200.0, 0.0, 25.0), FVector(60.0, 60.0, 25.0));
		const FVector Place = Scene.Find(Ahead);
		TestTrue(TEXT("A low cover there: beside it, not on it"), FMath::IsNearlyZero(Place.Z, 1.0));
	}
	{
		FLandingScene Scene;
		Scene.AddFloor();
		const TArray<FVector> Heaps = {FVector(200.0, 0.0, 0.0), FVector(200.0, 100.0, 0.0)};
		const FVector Place = Scene.Find(Ahead, Heaps);
		TestTrue(TEXT("Heaps there: clear of both"), KeyCardLanding::IsClear(Scene.Settings, Place, Heaps) && FMath::IsNearlyZero(Place.Z, 1.0));
	}
	{
		FLandingScene Scene;
		Scene.AddBox(FVector(-2450.0, 0.0, -10.0), FVector(2550.0, 5000.0, 10.0));
		const FVector Place = Scene.Find(Ahead);
		TestTrue(TEXT("A pit there: on the floor before its edge"), Place.X <= 100.0 - Scene.Settings.Room && FMath::IsNearlyZero(Place.Z, 1.0));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKeyCardLandingOddPlacesTest, "TypicalShooter.KeyCard.Landing.OddPlaces", KeyCardLandingTest::Flags)
bool FKeyCardLandingOddPlacesTest::RunTest(const FString& Parameters)
{
	using namespace KeyCardLandingTest;
	FLandingScene Scene;
	const FVector Spawn = Scene.Arena.SpawnPoints[0];
	TestTrue(TEXT("No floor anywhere: an enemy's spawn point"), Scene.Find(Ahead).Equals(Spawn, 1.0));
	Scene.AddFloor();
	for (const FVector& Body : {FVector(8000.0, 0.0, 100.0), FVector(0.0, 0.0, -5000.0), FVector(3000.0, 0.0, 100.0)})
	{
		Scene.Body = Body;
		const FVector Place = Scene.Find(Ahead);
		TestTrue(FString::Printf(TEXT("A boss at %s: in the arena, on its floor, at a spawn point"), *Body.ToCompactString()),
			Scene.Arena.FindCellFloor(Place).IsSet() && Place.Equals(Spawn, 1.0));
	}
	Scene.Body = FVector(0.0, 0.0, 100.0);
	TestTrue(TEXT("Heaps all around him: still a place, clear of them"), KeyCardLanding::IsClear(Scene.Settings, Scene.Find(Ahead, {FVector::ZeroVector, Ahead}), {FVector::ZeroVector, Ahead}));
	return true;
}

#endif
