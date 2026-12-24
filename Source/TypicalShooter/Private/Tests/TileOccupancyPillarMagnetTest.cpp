// A pillar drawn to the cover beside it (TileOccupancy R3b): the plane geometry, then the actor in a bare world.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
#include "TileTestContent.h"
#include "LevelGen/Rooms/LevelCover.h"
#include "LevelGen/Rooms/LevelCoverMagnet.h"

namespace TileOccupancyPillarMagnetTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	ALevelCover* SpawnCover(UWorld& World, const ELevelCoverKind Kind, const FTransform& Transform)
	{
		ALevelCover* Cover = World.SpawnActorDeferred<ALevelCover>(TileTestContent::GetPrefab(ELevelTileRole::Cover), Transform);
		Cover->SetKind(Kind);
		Cover->FinishSpawning(Transform);
		return Cover;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileOccupancyMagnetMathTest, "TypicalShooter.TileOccupancy.PillarMagnet.Math", TileOccupancyPillarMagnetTest::Flags)
bool FTileOccupancyMagnetMathTest::RunTest(const FString& Parameters)
{
	// A slab 40 x 200 standing at x = 300, turned 90 degrees: 200 along X, 40 along Y.
	FLevelCoverFootprint Slab{FVector2D(300.0, 0.0), FVector2D(20.0, 100.0), 90.f};
	TestTrue(TEXT("Closest point of a turned rectangle"), Slab.GetClosestPoint(FVector2D(300.0, -500.0)).Equals(FVector2D(300.0, -20.0), 0.01));
	TestTrue(TEXT("Its near end"), Slab.GetClosestPoint(FVector2D::ZeroVector).Equals(FVector2D(200.0, 0.0), 0.01));

	const FVector2D Shift = LevelCoverMagnet::GetShift(FVector2D::ZeroVector, 50.f, {Slab}, 1000.f);
	TestTrue(TEXT("Up to touching: 200 to the slab less the radius"), Shift.Equals(FVector2D(150.0, 0.0), 0.01));
	TestTrue(TEXT("At most MaxShift"), LevelCoverMagnet::GetShift(FVector2D::ZeroVector, 50.f, {Slab}, 60.f).Equals(FVector2D(60.0, 0.0), 0.01));
	TestTrue(TEXT("Nothing beside: stays"), LevelCoverMagnet::GetShift(FVector2D::ZeroVector, 50.f, {}, 1000.f).IsNearlyZero());
	TestTrue(TEXT("Already touching: stays"), LevelCoverMagnet::GetShift(FVector2D(160.0, 0.0), 50.f, {Slab}, 1000.f).IsNearlyZero());

	const FLevelCoverFootprint Far{FVector2D(0.0, -600.0), FVector2D(50.0, 50.0), 0.f};
	TestTrue(TEXT("Towards the nearest of several"), LevelCoverMagnet::GetShift(FVector2D::ZeroVector, 50.f, {Far, Slab}, 1000.f).Equals(FVector2D(150.0, 0.0), 0.01));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileOccupancyMagnetActorTest, "TypicalShooter.TileOccupancy.PillarMagnet.Actor", TileOccupancyPillarMagnetTest::Flags)
bool FTileOccupancyMagnetActorTest::RunTest(const FString& Parameters)
{
	using namespace TileOccupancyPillarMagnetTest;
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	ALevelCover* Pillar = SpawnCover(World, ELevelCoverKind::Pillar, FTransform(FVector(0.f, 0.f, 100.f)));
	// A slab beside, along X at y = 500 (its thickness across Y).
	ALevelCover* Slab = SpawnCover(World, ELevelCoverKind::Full, FTransform(FRotator(0.f, 90.f, 0.f), FVector(0.f, 500.f, 100.f)));
	const float Half = Pillar->PillarSize * 0.5f;
	Pillar->MagnetTo({Slab}, 1000.f);
	const float Expected = 500.f - Slab->Thickness * 0.5f - Half;
	TestTrue(TEXT("The pillar moves to the slab until it touches it"), Pillar->GetActorLocation().Equals(FVector(0.f, Expected, 100.f), 1.f));

	Pillar->SetActorLocation(FVector(0.f, 0.f, 100.f));
	Pillar->MagnetTo({Slab}, 100.f);
	TestTrue(TEXT("Not beyond its cell"), Pillar->GetActorLocation().Equals(FVector(0.f, 100.f, 100.f), 1.f));

	const FVector SlabAt = Slab->GetActorLocation();
	Slab->MagnetTo({Pillar}, 1000.f);
	TestTrue(TEXT("A slab stays put"), Slab->GetActorLocation().Equals(SlabAt, 0.1f));
	return true;
}

#endif
