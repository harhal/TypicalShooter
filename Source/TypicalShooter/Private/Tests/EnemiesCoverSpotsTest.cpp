// Tests for EnemyCoverSpots (enemy tactics R6): where an enemy can hide next to a cover and where it peeks from.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Cover/EnemyCoverSpots.h"
#include "Engine/HitResult.h"
#include "LevelGen/Rooms/LevelCover.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamage.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "Tests/ShootingTestFixture.h"
#include "TileTestContent.h"

namespace EnemiesCoverSpotsTest
{
	constexpr EAutomationTestFlags PureFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	FEnemyCoverSpotSettings Settings()
	{
		FEnemyCoverSpotSettings S;
		S.StandOff = 60.f;
		S.SpotSpacing = 120.f;
		S.PeekStep = 70.f;
		return S;
	}

	/** Slab 250 long, 40 thick at the origin facing +X (length along Y). */
	FEnemyCoverShape Slab(const bool bLow, const float Yaw = 0.f)
	{
		FEnemyCoverShape Shape;
		Shape.Transform = FTransform(FRotator(0.f, Yaw, 0.f), FVector(1000.f, 0.f, 0.f));
		Shape.bLow = bLow;
		Shape.Thickness = 40.f;
		Shape.Length = 250.f;
		return Shape;
	}

	int32 CountSide(const TArray<FEnemyCoverSpot>& Spots, const FVector& Normal)
	{
		return Spots.FilterByPredicate([&Normal](const FEnemyCoverSpot& Spot) { return Spot.Normal.Equals(Normal, 0.01); }).Num();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverSpotsHalfTest, "TypicalShooter.Enemies.Cover.Spots.HalfSlab", EnemiesCoverSpotsTest::PureFlags)
bool FEnemiesCoverSpotsHalfTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCoverSpotsTest;
	const TArray<FEnemyCoverSpot> Spots = EnemyCoverSpots::Build(Slab(true), Settings());
	TestEqual(TEXT("Two along the length on each side"), Spots.Num(), 4);
	TestEqual(TEXT("Front side"), CountSide(Spots, FVector(1.f, 0.f, 0.f)), 2);
	TestEqual(TEXT("Back side"), CountSide(Spots, FVector(-1.f, 0.f, 0.f)), 2);
	for (const FEnemyCoverSpot& Spot : Spots)
	{
		TestTrue(TEXT("Low cover: crouch behind it"), Spot.bLow);
		TestEqual(TEXT("Half thickness + stand-off from the centre line"), FMath::Abs(Spot.Location.X - 1000.0), 80.0, 0.1);
		TestTrue(TEXT("Along the slab"), FMath::Abs(Spot.Location.Y) <= 125.0);
		TestTrue(TEXT("Peeks by standing up where it is"), Spot.PeekPoints.Num() == 1 && Spot.PeekPoints[0].Equals(Spot.Location, 0.1));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverSpotsFullTest, "TypicalShooter.Enemies.Cover.Spots.FullSlab", EnemiesCoverSpotsTest::PureFlags)
bool FEnemiesCoverSpotsFullTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCoverSpotsTest;
	const TArray<FEnemyCoverSpot> Spots = EnemyCoverSpots::Build(Slab(false), Settings());
	TestEqual(TEXT("One at each end on each side"), Spots.Num(), 4);
	for (const FEnemyCoverSpot& Spot : Spots)
	{
		TestFalse(TEXT("High cover: stands"), Spot.bLow);
		if (!TestEqual(TEXT("One peek point"), Spot.PeekPoints.Num(), 1))
		{
			continue;
		}
		const FVector& Peek = Spot.PeekPoints[0];
		TestEqual(TEXT("Peek: same distance from the slab"), Peek.X, Spot.Location.X, 0.1);
		TestEqual(TEXT("Peek: a step past the end of the slab"), FMath::Abs(Peek.Y), 195.0, 0.1);
		TestTrue(TEXT("Peek: past its own end"), FMath::Sign(Peek.Y) == FMath::Sign(Spot.Location.Y));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverSpotsPillarTest, "TypicalShooter.Enemies.Cover.Spots.Pillar", EnemiesCoverSpotsTest::PureFlags)
bool FEnemiesCoverSpotsPillarTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCoverSpotsTest;
	FEnemyCoverShape Shape;
	Shape.bPillar = true;
	Shape.PillarSize = 160.f;
	const TArray<FEnemyCoverSpot> Spots = EnemyCoverSpots::Build(Shape, Settings());
	TestEqual(TEXT("One on each side"), Spots.Num(), 4);
	for (const FEnemyCoverSpot& Spot : Spots)
	{
		TestEqual(TEXT("Half size + stand-off from the centre"), Spot.Location.Size2D(), 140.0, 0.1);
		TestTrue(TEXT("Normal points away from the pillar"), (Spot.Location.GetSafeNormal2D() - Spot.Normal).IsNearlyZero(0.01));
		TestEqual(TEXT("Peeks past either edge"), Spot.PeekPoints.Num(), 2);
		for (const FVector& Peek : Spot.PeekPoints)
		{
			const FVector Side = Peek - Spot.Location;
			TestEqual(TEXT("Sideways, a step past the edge"), Side.Size2D(), 150.0, 0.1);
			TestEqual(TEXT("Sideways = across the normal"), FVector::DotProduct(Side, Spot.Normal), 0.0, 0.1);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverSpotsCornerTest, "TypicalShooter.Enemies.Cover.Spots.Corner", EnemiesCoverSpotsTest::PureFlags)
bool FEnemiesCoverSpotsCornerTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCoverSpotsTest;
	FEnemyCoverShape Shape;
	Shape.bCorner = true;
	// Each wall Length long from the origin at +-60 degrees (TileOccupancy R8).
	Shape.Length = 460.f;
	const TArray<FEnemyCoverSpot> Spots = EnemyCoverSpots::Build(Shape, Settings());
	if (!TestEqual(TEXT("One spot inside the corner"), Spots.Num(), 1))
	{
		return false;
	}
	const FEnemyCoverSpot& Spot = Spots[0];
	TestTrue(TEXT("On its bisector, inside (towards +X)"), Spot.Location.X > 0.f && FMath::IsNearlyZero(Spot.Location.Y, 0.1));
	TestTrue(TEXT("Normal points into the opening"), Spot.Normal.Equals(FVector(1.f, 0.f, 0.f), 0.01));
	for (const float Side : {1.f, -1.f})
	{
		// Clear of the wall at 60 * Side: its distance to the wall's line.
		const FVector2D Along(FMath::Cos(FMath::DegreesToRadians(60.f * Side)), FMath::Sin(FMath::DegreesToRadians(60.f * Side)));
		const double Off = FMath::Abs(FVector2D::CrossProduct(Along, FVector2D(Spot.Location)));
		TestTrue(FString::Printf(TEXT("Clear of the wall at %.0f (%.0f)"), 60.f * Side, Off), Off >= 0.5 * Shape.Thickness + Settings().StandOff - 0.1);
	}
	TestEqual(TEXT("Peeks past either wall's end"), Spot.PeekPoints.Num(), 2);
	for (const FVector& Peek : Spot.PeekPoints)
	{
		TestTrue(TEXT("Past the end of a wall"), Peek.Size2D() > Shape.Length);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverSpotsRotatedTest, "TypicalShooter.Enemies.Cover.Spots.Rotated", EnemiesCoverSpotsTest::PureFlags)
bool FEnemiesCoverSpotsRotatedTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCoverSpotsTest;
	const TArray<FEnemyCoverSpot> Spots = EnemyCoverSpots::Build(Slab(true, 90.f), Settings());
	TestEqual(TEXT("Turned by 90: sides face +Y"), CountSide(Spots, FVector(0.f, 1.f, 0.f)), 2);
	TestEqual(TEXT("... and -Y"), CountSide(Spots, FVector(0.f, -1.f, 0.f)), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverSpotsFromActorTest, "TypicalShooter.Enemies.Cover.Spots.FromLevelCover", ShootingTest::Flags)
bool FEnemiesCoverSpotsFromActorTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const FTransform Transform(FRotator::ZeroRotator, FVector(500.f, 0.f, 0.f));
	ALevelCover* Cover = F.World->SpawnActorDeferred<ALevelCover>(TileTestContent::GetPrefab(ELevelTileRole::Cover), Transform);
	Cover->SetKind(ELevelCoverKind::DestructibleHalf);
	TestFalse(TEXT("Half cover stands full height for now: no low cover (TileOccupancy R6)"), EnemyCoverSpots::ShapeOf(*Cover).bLow);
	Cover->HalfHeight = 110.f;
	Cover->FinishSpawning(Transform);

	const FEnemyCoverShape Shape = EnemyCoverSpots::ShapeOf(*Cover);
	TestTrue(TEXT("A lowered half cover is low"), Shape.bLow);
	TestFalse(TEXT("Not a pillar"), Shape.bPillar);
	TestEqual(TEXT("Length from the actor"), Shape.Length, Cover->Length);
	TestTrue(TEXT("Spots of a standing cover"), EnemyCoverSpots::FromCover(*Cover, EnemiesCoverSpotsTest::Settings()).Num() > 0);

	FShotDamage Damage;
	Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 1000.f);
	Cover->GetDamageReceiver()->ReceiveShotDamage(Damage, FHitResult());
	TestTrue(TEXT("Broken"), Cover->IsBroken());
	TestEqual(TEXT("A broken cover gives no spots"), EnemyCoverSpots::FromCover(*Cover, EnemiesCoverSpotsTest::Settings()).Num(), 0);
	return true;
}

#endif
