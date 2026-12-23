// The reward and spawn point prefabs of the grey set and the run's styles (NoConstantsInCode R1-R3): put together in the
// blueprint; a reward stands on its podium under the lamps of what powers it, an enemy appears on the floor unhindered.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "RunContentTestFixture.h"
#include "ShootingTestFixture.h"
#include "TileTestContent.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/States/LevelPowerLampsComponent.h"
#include "LevelGen/Tiles/LevelTilePoints.h"
#include "LevelGen/Tiles/LevelTileMeasure.h"

namespace LevelTilesPointContentTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** The single point of Points, inside the cell and not under its floor. */
	bool IsInCell(const TArray<FTransform>& Points)
	{
		return Points.Num() == 1 && Points[0].GetLocation().Size2D() < FLevelRoomGeometry::FromSettings().TileSize / 2.0 && Points[0].GetLocation().Z >= 0.0;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesRewardPointContentTest, "TypicalShooter.LevelTiles.RewardPointContent", LevelTilesPointContentTest::Flags)
bool FLevelTilesRewardPointContentTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesPointContentTest;
	const TArray<UClass*> Prefabs = RunContentTest::GetPrefabs(ELevelTileRole::RewardPoint);
	TestTrue(TEXT("The run's styles have reward points"), Prefabs.Num() > 1);
	ShootingTest::FWorldFixture Fixture(true);
	for (UClass* Prefab : Prefabs)
	{
		const FString Name = Prefab->GetName();
		TestTrue(Name + TEXT(" is put together in the blueprint"), TileTestContent::IsPutTogetherInBlueprint(*Fixture.World, Prefab));
		// The builder reads the points from the class, without an actor.
		const TArray<FTransform> Points = LevelTilePoints::Collect(Prefab).Rewards;
		if (!TestTrue(Name + TEXT(" has one reward point in its cell"), IsInCell(Points)))
		{
			continue;
		}
		AActor* Actor = Fixture.World->SpawnActor<AActor>(Prefab, FTransform::Identity);
		const FVector Point = Points[0].GetLocation();
		FHitResult Hit;
		TestTrue(Name + TEXT(": the reward stands on it"), Fixture.World->LineTraceSingleByChannel(Hit, Point + FVector(0.0, 0.0, 50.0), Point - FVector(0.0, 0.0, 5.0), ECC_Pawn)
			&& FMath::IsNearlyEqual(Hit.ImpactPoint.Z, Point.Z, 1.0));
		const ULevelPowerLampsComponent* Lamps = Actor->FindComponentByClass<ULevelPowerLampsComponent>();
		TestTrue(Name + TEXT(": power lamps over the reward"), Lamps && Lamps->GetComponentLocation().Z > Point.Z);
		Actor->Destroy();
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesSpawnPointContentTest, "TypicalShooter.LevelTiles.SpawnPointContent", LevelTilesPointContentTest::Flags)
bool FLevelTilesSpawnPointContentTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesPointContentTest;
	const TArray<UClass*> Prefabs = RunContentTest::GetPrefabs(ELevelTileRole::SpawnPoint);
	TestTrue(TEXT("The run's styles have spawn points"), Prefabs.Num() > 1);
	ShootingTest::FWorldFixture Fixture(true);
	for (UClass* Prefab : Prefabs)
	{
		const FString Name = Prefab->GetName();
		TestTrue(Name + TEXT(" is put together in the blueprint"), TileTestContent::IsPutTogetherInBlueprint(*Fixture.World, Prefab));
		const TArray<FTransform> Points = LevelTilePoints::Collect(Prefab).Spawns;
		if (!TestTrue(Name + TEXT(" has one spawn point in its cell"), IsInCell(Points)))
		{
			continue;
		}
		const FLevelTileMeasure Measure = LevelTileMeasure::Measure(*Fixture.World, *Prefab);
		TestTrue(Name + TEXT(" is seen"), Measure.Bounds.IsValid && Measure.Bounds.GetSize().GetMax() > 0.0);
		AActor* Actor = Fixture.World->SpawnActor<AActor>(Prefab, FTransform::Identity);
		FHitResult Hit;
		const FVector Pawn = Points[0].GetLocation() + FVector(0.0, 0.0, 90.0);
		TestFalse(Name + TEXT(": an enemy fits there"), Fixture.World->OverlapBlockingTestByChannel(Pawn, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(34.f, 88.f)));
		Actor->Destroy();
	}
	return true;
}

#endif
