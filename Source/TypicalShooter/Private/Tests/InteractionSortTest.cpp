// Tests for InteractionCandidates: score = weighted distance from the camera + angle from its view direction.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Interaction/InteractionCandidates.h"

namespace InteractionSortTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	InteractionCandidates::FSortParams Params(const float DistanceWeight, const float AngleWeight)
	{
		InteractionCandidates::FSortParams P;
		P.ViewLocation = FVector::ZeroVector;
		P.ViewDirection = FVector(2.f, 0.f, 0.f); // not normalized on purpose
		P.Range = 200.f;
		P.DistanceWeight = DistanceWeight;
		P.AngleWeight = AngleWeight;
		return P;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInteractionSortScoreTest, "TypicalShooter.Interaction.Sort.Score", InteractionSortTest::Flags)
bool FInteractionSortScoreTest::RunTest(const FString& Parameters)
{
	using namespace InteractionSortTest;
	const InteractionCandidates::FSortParams P = Params(1.f, 2.f);
	// Straight ahead at half range: 1 * 0.5 + 2 * 0.
	TestEqual(TEXT("Ahead"), InteractionCandidates::Score(P, FVector(100.f, 0.f, 0.f)), 0.5f, 1e-4f);
	// To the side at full range: 1 * 1 + 2 * (90 / 180).
	TestEqual(TEXT("Side"), InteractionCandidates::Score(P, FVector(0.f, 200.f, 0.f)), 2.f, 1e-4f);
	// Behind at half range: 1 * 0.5 + 2 * 1.
	TestEqual(TEXT("Behind"), InteractionCandidates::Score(P, FVector(-100.f, 0.f, 0.f)), 2.5f, 1e-4f);
	// At the camera itself: no direction, angle counts as zero.
	TestEqual(TEXT("At camera"), InteractionCandidates::Score(P, FVector::ZeroVector), 0.f, 1e-4f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInteractionSortOrderTest, "TypicalShooter.Interaction.Sort.Order", InteractionSortTest::Flags)
bool FInteractionSortOrderTest::RunTest(const FString& Parameters)
{
	using namespace InteractionSortTest;
	// 0: near but to the side, 1: farther but straight ahead, 2: behind.
	const TArray<FVector> Locations = {FVector(0.f, 50.f, 0.f), FVector(150.f, 0.f, 0.f), FVector(-60.f, 0.f, 0.f)};

	TestEqual(TEXT("Angle dominates"), InteractionCandidates::SortOrder(Params(1.f, 2.f), Locations), TArray<int32>{1, 0, 2});
	TestEqual(TEXT("Distance only"), InteractionCandidates::SortOrder(Params(1.f, 0.f), Locations), TArray<int32>{0, 2, 1});
	TestEqual(TEXT("Empty"), InteractionCandidates::SortOrder(Params(1.f, 1.f), {}).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInteractionSortStableTest, "TypicalShooter.Interaction.Sort.Stable", InteractionSortTest::Flags)
bool FInteractionSortStableTest::RunTest(const FString& Parameters)
{
	using namespace InteractionSortTest;
	// Mirror images score the same and keep their input order, whichever comes first.
	const TArray<FVector> Left = {FVector(100.f, 80.f, 0.f), FVector(100.f, -80.f, 0.f), FVector(50.f, 0.f, 0.f)};
	TestEqual(TEXT("Ties keep input order"), InteractionCandidates::SortOrder(Params(1.f, 1.f), Left), TArray<int32>{2, 0, 1});
	const TArray<FVector> Right = {FVector(100.f, -80.f, 0.f), FVector(100.f, 80.f, 0.f), FVector(50.f, 0.f, 0.f)};
	TestEqual(TEXT("Ties keep input order (swapped)"), InteractionCandidates::SortOrder(Params(1.f, 1.f), Right), TArray<int32>{2, 0, 1});
	return true;
}

#endif
