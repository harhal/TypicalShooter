// The ramp prefabs of the grey set and the run's styles (NoConstantsInCode R1-R3): put together in the blueprint, and leading
// from the floor of their cell at its -X face up to the next layer at its +X face without a step.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "RunContentTestFixture.h"
#include "ShootingTestFixture.h"
#include "TileTestContent.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"

namespace LevelTilesRampContentTest
{
	/** Height of what a pawn stands on at X / Y of a ramp at the origin; unset where it finds nothing it can walk on. */
	TOptional<double> GetFloor(const UWorld& World, const double X, const double Y, const double From)
	{
		FHitResult Hit;
		const bool bHit = World.LineTraceSingleByChannel(Hit, FVector(X, Y, From), FVector(X, Y, -100.0), ECC_Pawn);
		// The engine's default walkable slope is 44.8 degrees.
		return bHit && Hit.ImpactNormal.Z > 0.71 ? TOptional<double>(Hit.ImpactPoint.Z) : TOptional<double>();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesRampContentTest, "TypicalShooter.LevelTiles.RampContent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelTilesRampContentTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesRampContentTest;
	const TArray<UClass*> Prefabs = RunContentTest::GetPrefabs(ELevelTileRole::Elevator);
	TestTrue(TEXT("The run's styles have ramps"), Prefabs.Num() > 1);
	ShootingTest::FWorldFixture Fixture(true);
	const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	/** What a character steps over without a jump. */
	const double Step = 45.0;
	const double Half = Geometry.TileSize / 2.0;
	for (UClass* Prefab : Prefabs)
	{
		const FString Name = Prefab->GetName();
		TestTrue(Name + TEXT(" is put together in the blueprint"), TileTestContent::IsPutTogetherInBlueprint(*Fixture.World, Prefab));
		AActor* Actor = Fixture.World->SpawnActor<AActor>(Prefab, FTransform::Identity);
		// Along the middle and both sides of the face it starts from.
		for (const double Y : {-Half / 2.0, 0.0, Half / 2.0})
		{
			double Last = 0.0;
			bool bWalkable = true;
			for (double X = -Half + 5.0; X <= Half - 5.0; X += 10.0)
			{
				const TOptional<double> Floor = GetFloor(*Fixture.World, X, Y, Geometry.LayerHeight + 100.0);
				bWalkable &= Floor && FMath::Abs(*Floor - Last) < Step;
				Last = Floor.Get(Last);
			}
			TestTrue(FString::Printf(TEXT("%s: walkable all the way at Y = %.0f"), *Name, Y), bWalkable);
			TestTrue(FString::Printf(TEXT("%s: ends at the next layer at Y = %.0f"), *Name, Y), FMath::Abs(Last - Geometry.LayerHeight) < Step);
		}
		if (Actor)
		{
			Actor->Destroy();
		}
	}
	return true;
}

#endif
