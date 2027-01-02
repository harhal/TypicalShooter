// Tests for EnemyPositioning::ChooseStandPoint: keep within [Min, Max] of the target, come closer without line of sight.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/EnemyPositioning.h"

namespace EnemiesPositioningTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	FEnemyStandQuery Query(const FVector& Self, const bool bLineOfSight = true)
	{
		FEnemyStandQuery Q;
		Q.Self = Self;
		Q.Target = FVector(0.f, 0.f, 50.f);
		Q.MinDistance = 800.f;
		Q.MaxDistance = 1600.f;
		Q.JitterDegrees = 20.f;
		Q.FlankDegrees = 60.f;
		Q.SweepStepDegrees = 30.f;
		Q.bHasLineOfSight = bLineOfSight;
		return Q;
	}

	float Distance2D(const FVector& A, const FVector& B) { return FVector::Dist2D(A, B); }

	float AngleDegrees(const FVector& A, const FVector& B)
	{
		return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(A.GetSafeNormal2D() | B.GetSafeNormal2D(), -1.f, 1.f)));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesPositioningInsideTest, "TypicalShooter.Enemies.Positioning.InsideBandStays", EnemiesPositioningTest::Flags)
bool FEnemiesPositioningInsideTest::RunTest(const FString& Parameters)
{
	FRandomStream Random(1);
	const FEnemyStandQuery Q = EnemiesPositioningTest::Query(FVector(1200.f, 0.f, 100.f));
	FVector Point;
	TestFalse(TEXT("Inside the band: no need to move"), EnemyPositioning::ChooseStandPoint(Q, Random, Point));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesPositioningCloseTest, "TypicalShooter.Enemies.Positioning.TooCloseBacksOff", EnemiesPositioningTest::Flags)
bool FEnemiesPositioningCloseTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesPositioningTest;
	FRandomStream Random(2);
	const FEnemyStandQuery Q = Query(FVector(0.f, 300.f, 100.f));
	FVector Point;
	TestTrue(TEXT("Too close: move"), EnemyPositioning::ChooseStandPoint(Q, Random, Point));
	TestEqual(TEXT("To the middle of the band"), Distance2D(Point, Q.Target), 1200.f, 1.f);
	TestTrue(TEXT("Away on the same side (within jitter)"), AngleDegrees(Point - Q.Target, Q.Self - Q.Target) <= Q.JitterDegrees + 0.1f);
	TestEqual(TEXT("Keeps own height"), Point.Z, 100.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesPositioningFarTest, "TypicalShooter.Enemies.Positioning.TooFarApproaches", EnemiesPositioningTest::Flags)
bool FEnemiesPositioningFarTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesPositioningTest;
	for (int32 Seed = 0; Seed < 20; ++Seed)
	{
		FRandomStream Random(Seed);
		const FEnemyStandQuery Q = Query(FVector(-4000.f, 1000.f, 100.f));
		FVector Point;
		TestTrue(TEXT("Too far: move"), EnemyPositioning::ChooseStandPoint(Q, Random, Point));
		TestEqual(TEXT("To the middle of the band"), Distance2D(Point, Q.Target), 1200.f, 1.f);
		TestTrue(TEXT("Random offset stays within the jitter"), AngleDegrees(Point - Q.Target, Q.Self - Q.Target) <= Q.JitterDegrees + 0.1f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesPositioningNoSightTest, "TypicalShooter.Enemies.Positioning.NoLineOfSightApproaches", EnemiesPositioningTest::Flags)
bool FEnemiesPositioningNoSightTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesPositioningTest;
	FRandomStream Random(3);
	const FEnemyStandQuery Q = Query(FVector(1200.f, 0.f, 100.f), false);
	FVector Point;
	TestTrue(TEXT("No line of sight: move even inside the band"), EnemyPositioning::ChooseStandPoint(Q, Random, Point));
	TestEqual(TEXT("To the near edge of the band"), Distance2D(Point, Q.Target), 800.f, 1.f);
	TestTrue(TEXT("Flanks within the flank angle"), AngleDegrees(Point - Q.Target, Q.Self - Q.Target) <= Q.FlankDegrees + 0.1f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesPositioningReachableTest, "TypicalShooter.Enemies.Positioning.TurnsAwayFromUnreachablePoints", EnemiesPositioningTest::Flags)
bool FEnemiesPositioningReachableTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesPositioningTest;
	// Enemy between the target and a wall at X = -1000: backing straight off would leave the arena.
	FEnemyStandQuery Q = Query(FVector(-300.f, 0.f, 100.f));
	Q.Target = FVector(0.f, 0.f, 100.f);
	const auto InsideArena = [](FVector& Point) { return Point.X > -1000.f; };
	for (int32 Seed = 0; Seed < 20; ++Seed)
	{
		FRandomStream Random(Seed);
		FVector Point;
		TestTrue(TEXT("Finds a reachable point"), EnemyPositioning::ChooseReachableStandPoint(Q, Random, InsideArena, Point));
		TestTrue(TEXT("The point is reachable"), Point.X > -1000.f);
		TestEqual(TEXT("Still in the middle of the band"), Distance2D(Point, Q.Target), 1200.f, 1.f);
	}

	FRandomStream Random(1);
	FVector Point;
	const auto Nowhere = [](FVector&) { return false; };
	TestFalse(TEXT("Nothing reachable: no move"), EnemyPositioning::ChooseReachableStandPoint(Q, Random, Nowhere, Point));

	const auto Snap = [](FVector& P) { P.Z = 0.f; return true; };
	EnemyPositioning::ChooseReachableStandPoint(Q, Random, Snap, Point);
	TestEqual(TEXT("The acceptor may adjust the point (navmesh projection)"), Point.Z, 0.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesPositioningPlatformTest, "TypicalShooter.Enemies.Positioning.ReachesTargetOnPlatform", EnemiesPositioningTest::Flags)
bool FEnemiesPositioningPlatformTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesPositioningTest;
	// A melee enemy on the floor, its target on a platform of 500 around: at the enemy's height its band is inside the platform.
	FEnemyStandQuery Q = Query(FVector(-900.f, 0.f, 50.f), false);
	Q.Target = FVector(0.f, 0.f, 300.f);
	Q.MinDistance = 0.f;
	Q.MaxDistance = 300.f;
	const auto OutsidePlatform = [&Q](FVector& Point) { return Distance2D(Point, Q.Target) > 500.f || Point.Z > 200.f; };
	for (const bool bSector : {false, true})
	{
		Q.SectorYaw = bSector ? TOptional<float>(90.f) : TOptional<float>();
		Q.SectorHalfWidth = 45.f;
		FRandomStream Random(1);
		FVector Point;
		TestTrue(TEXT("Finds a point"), EnemyPositioning::ChooseReachableStandPoint(Q, Random, OutsidePlatform, Point));
		TestTrue(TEXT("In the band, on the platform"), Distance2D(Point, Q.Target) <= Q.MaxDistance && Point.Z > 200.f);
	}

	// Where its own floor has room it stays on it.
	FRandomStream Random(1);
	FVector Point;
	const auto Anywhere = [](FVector&) { return true; };
	TestTrue(TEXT("Finds a point below"), EnemyPositioning::ChooseReachableStandPoint(Q, Random, Anywhere, Point));
	TestEqual(TEXT("At its own height"), Point.Z, Q.Self.Z);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesPositioningSectorWallTest, "TypicalShooter.Enemies.Positioning.SectorKeptNearWall", EnemiesPositioningTest::Flags)
bool FEnemiesPositioningSectorWallTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesPositioningTest;
	// A round arena of 1000 around the target, the band is 800-1600: its middle is behind the wall all around, but the
	// sector still has room at the near part of the band.
	FEnemyStandQuery Q = Query(FVector(-900.f, 0.f, 100.f));
	Q.SectorYaw = 90.f;
	Q.SectorHalfWidth = 45.f;
	const auto InsideArena = [&Q](FVector& Point) { return Distance2D(Point, Q.Target) < 1000.f; };
	for (int32 Seed = 0; Seed < 20; ++Seed)
	{
		FRandomStream Random(Seed);
		FVector Point;
		TestTrue(TEXT("Finds a point"), EnemyPositioning::ChooseReachableStandPoint(Q, Random, InsideArena, Point));
		TestTrue(TEXT("Within the band"), Distance2D(Point, Q.Target) >= 800.f - 1.f);
		TestTrue(TEXT("In its sector"), AngleDegrees(Point - Q.Target, FVector(0.f, 1.f, 0.f)) <= 45.f + 0.1f);
	}

	// The whole sector is blocked: around the target, as without a sector.
	const auto OtherHalf = [](FVector& Point) { return Point.Y < 0.f; };
	FRandomStream Random(1);
	FVector Point;
	TestTrue(TEXT("Nothing in the sector: turns out of it"), EnemyPositioning::ChooseReachableStandPoint(Q, Random, OtherHalf, Point));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesPositioningSameSpotTest, "TypicalShooter.Enemies.Positioning.OnTopOfTarget", EnemiesPositioningTest::Flags)
bool FEnemiesPositioningSameSpotTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesPositioningTest;
	FRandomStream Random(4);
	const FEnemyStandQuery Q = Query(FVector(0.f, 0.f, 100.f));
	FVector Point;
	TestTrue(TEXT("On top of the target: move"), EnemyPositioning::ChooseStandPoint(Q, Random, Point));
	TestEqual(TEXT("Some direction, middle of the band"), Distance2D(Point, Q.Target), 1200.f, 1.f);
	return true;
}

#endif
