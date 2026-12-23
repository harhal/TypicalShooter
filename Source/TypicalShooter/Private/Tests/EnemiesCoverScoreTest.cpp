// Tests for EnemyCoverChoice (enemy tactics R8): which cover spot an enemy takes - shielded from the target, in its band,
// close to its sector, a short walk, the target in sight from the peek point.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Cover/EnemyCoverChoice.h"
#include "Enemies/Cover/EnemyCoverSubsystem.h"
#include "LevelGen/Rooms/LevelCover.h"
#include "Tests/ShootingTestFixture.h"
#include "TileTestContent.h"

namespace EnemiesCoverScoreTest
{
	constexpr EAutomationTestFlags PureFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	FEnemyCoverScoreSettings Settings()
	{
		FEnemyCoverScoreSettings S;
		S.ProtectAngle = 60.f;
		S.SectorWeight = 1.f;
		S.TravelWeight = 1.f;
		S.TravelDistance = 1000.f;
		S.PeekSightBonus = 0.5f;
		S.HiddenEyeHeightLow = 70.f;
		S.HiddenEyeHeightHigh = 150.f;
		S.PeekEyeHeight = 150.f;
		return S;
	}

	/** Target at the origin, band 500-1500. */
	FEnemyCoverRequest Request(const FVector& Self = FVector(1000.f, 0.f, 0.f))
	{
		FEnemyCoverRequest R;
		R.Self = Self;
		R.Target = FVector::ZeroVector;
		R.TargetEyes = FVector(0.f, 0.f, 160.f);
		R.MinDistance = 500.f;
		R.MaxDistance = 1500.f;
		return R;
	}

	/** A spot at Location hiding from a target at the origin (its normal points away from the origin). */
	FEnemyCoverSpot Spot(const FVector& Location)
	{
		FEnemyCoverSpot S;
		S.Location = Location;
		S.Normal = Location.GetSafeNormal2D();
		S.PeekPoints.Add(Location);
		return S;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverScoreBandTest, "TypicalShooter.Enemies.Cover.Score.Band", EnemiesCoverScoreTest::PureFlags)
bool FEnemiesCoverScoreBandTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCoverScoreTest;
	TestTrue(TEXT("In the band"), EnemyCoverChoice::Score(Spot(FVector(800.f, 0.f, 0.f)), Request(), false, Settings()).IsSet());
	TestFalse(TEXT("Too close"), EnemyCoverChoice::Score(Spot(FVector(400.f, 0.f, 0.f)), Request(), false, Settings()).IsSet());
	TestFalse(TEXT("Too far"), EnemyCoverChoice::Score(Spot(FVector(1600.f, 0.f, 0.f)), Request(), false, Settings()).IsSet());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverScoreProtectsTest, "TypicalShooter.Enemies.Cover.Score.FacesAway", EnemiesCoverScoreTest::PureFlags)
bool FEnemiesCoverScoreProtectsTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCoverScoreTest;
	FEnemyCoverSpot Behind = Spot(FVector(800.f, 0.f, 0.f));
	TestTrue(TEXT("Cover between the spot and the target"), EnemyCoverChoice::Score(Behind, Request(), false, Settings()).IsSet());

	FEnemyCoverSpot Front = Behind;
	Front.Normal = -Front.Normal;
	TestFalse(TEXT("Target on the spot's own side"), EnemyCoverChoice::Score(Front, Request(), false, Settings()).IsSet());

	FEnemyCoverSpot Grazing = Behind;
	Grazing.Normal = FRotator(0.f, 70.f, 0.f).RotateVector(Behind.Normal);
	TestFalse(TEXT("Target past the protect angle"), EnemyCoverChoice::Score(Grazing, Request(), false, Settings()).IsSet());
	Grazing.Normal = FRotator(0.f, 50.f, 0.f).RotateVector(Behind.Normal);
	TestTrue(TEXT("Within the protect angle"), EnemyCoverChoice::Score(Grazing, Request(), false, Settings()).IsSet());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverScorePrefersTest, "TypicalShooter.Enemies.Cover.Score.Prefers", EnemiesCoverScoreTest::PureFlags)
bool FEnemiesCoverScorePrefersTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCoverScoreTest;
	const FEnemyCoverSpot East = Spot(FVector(800.f, 0.f, 0.f));
	const FEnemyCoverSpot North = Spot(FVector(0.f, 800.f, 0.f));

	FEnemyCoverRequest InSector = Request(FVector(600.f, 600.f, 0.f)); // the same walk to both
	InSector.SectorYaw = 90.f;
	TestTrue(TEXT("Closer to the sector: better (lower)"),
		*EnemyCoverChoice::Score(North, InSector, false, Settings()) < *EnemyCoverChoice::Score(East, InSector, false, Settings()));

	const FEnemyCoverRequest NearEast = Request(FVector(900.f, 100.f, 0.f));
	TestTrue(TEXT("Shorter walk: better"),
		*EnemyCoverChoice::Score(East, NearEast, false, Settings()) < *EnemyCoverChoice::Score(North, NearEast, false, Settings()));

	TestTrue(TEXT("Target in sight from the peek point: better"),
		*EnemyCoverChoice::Score(East, NearEast, true, Settings()) < *EnemyCoverChoice::Score(East, NearEast, false, Settings()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverScorePickTest, "TypicalShooter.Enemies.Cover.Score.PickBest", EnemiesCoverScoreTest::PureFlags)
bool FEnemiesCoverScorePickTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCoverScoreTest;
	TArray<FEnemyCoverCandidate> Candidates;
	Candidates.Add({{nullptr, 0}, Spot(FVector(950.f, 0.f, 0.f))});  // best: next to the enemy
	Candidates.Add({{nullptr, 1}, Spot(FVector(0.f, 400.f, 0.f))});  // out of the band
	Candidates.Add({{nullptr, 2}, Spot(FVector(0.f, -900.f, 0.f))}); // usable, far walk

	const auto All = [](FEnemyCoverCandidate&, bool& bPeekSees) { bPeekSees = false; return true; };
	TOptional<FEnemyCoverCandidate> Best = EnemyCoverChoice::PickBest(Candidates, Request(), Settings(), All);
	TestTrue(TEXT("The nearest"), Best.IsSet() && Best->Handle.Index == 0);

	const auto NotFirst = [](FEnemyCoverCandidate& Candidate, bool& bPeekSees) { bPeekSees = false; return Candidate.Handle.Index != 0; };
	Best = EnemyCoverChoice::PickBest(Candidates, Request(), Settings(), NotFirst);
	TestTrue(TEXT("The world check rejects it: the next usable"), Best.IsSet() && Best->Handle.Index == 2);

	const auto None = [](FEnemyCoverCandidate&, bool&) { return false; };
	TestFalse(TEXT("Nothing usable"), EnemyCoverChoice::PickBest(Candidates, Request(), Settings(), None).IsSet());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverScoreWorldTest, "TypicalShooter.Enemies.Cover.Score.World", ShootingTest::Flags)
bool FEnemiesCoverScoreWorldTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCoverScoreTest;
	const ShootingTest::FWorldFixture F(true);
	const FTransform Transform(FRotator::ZeroRotator, FVector(1000.f, 0.f, 0.f));
	ALevelCover* Cover = F.World->SpawnActorDeferred<ALevelCover>(TileTestContent::GetPrefab(ELevelTileRole::Cover), Transform);
	Cover->SetKind(ELevelCoverKind::Half);
	Cover->FinishSpawning(Transform);
	AActor* Enemy = F.World->SpawnActor<AActor>();

	const TOptional<FEnemyCoverCandidate> Best = EnemyCoverChoice::FindBest(*F.World, Enemy, Request(FVector(1400.f, 300.f, 0.f)), Settings());
	if (!TestTrue(TEXT("A spot behind the half slab"), Best.IsSet()))
	{
		return false;
	}
	TestTrue(TEXT("On the far side from the target"), Best->Spot.Normal.X > 0.9 && Best->Spot.Location.X > 1000.0);

	FEnemyCoverRequest FromAbove = Request(FVector(1400.f, 300.f, 0.f));
	FromAbove.TargetEyes = FVector(0.f, 0.f, 2000.f);
	TestFalse(TEXT("A target looking down over the slab: not shielded"),
		EnemyCoverChoice::FindBest(*F.World, Enemy, FromAbove, Settings()).IsSet());
	return true;
}

#endif
