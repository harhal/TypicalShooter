// Scrap on the floor (DeathEffects R7): how much lies, where it runs together, and that the size of a pile shows it.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/DataValidation.h"
#include "StaticMeshResources.h"
#include "Tests/ScrapTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScrapPilesMergeTest, "TypicalShooter.Scrap.Piles.MergeUpToAFullOne", ShootingTest::Flags)
bool FScrapPilesMergeTest::RunTest(const FString& Parameters)
{
	const ScrapTest::FScene S;
	TestTrue(TEXT("It falls on the floor"), S.Leave(0.5f));
	TestEqual(TEXT("One pile"), S.Amounts(), TArray<float>{0.5f});
	TestTrue(TEXT("... under the place it fell from"), S.Scrap().GetPiles()[0]->GetActorLocation().Equals(FVector::ZeroVector, 1.0));
	S.Leave(0.25f, FVector(50.0, 0.0, 0.0));
	TestEqual(TEXT("Scrap close by goes into it"), S.Amounts(), TArray<float>{0.75f});
	S.Leave(0.5f, FVector(50.0, 0.0, 0.0));
	TestEqual(TEXT("It fills up, the rest makes a second one"), S.Amounts(), TArray<float>({1.f, 0.25f}));
	const TArray<AScrapPile*> Two = S.Scrap().GetPiles();
	TestTrue(TEXT("... aside of it"), FVector::Dist2D(Two[0]->GetActorLocation(), Two[1]->GetActorLocation()) >= ScrapTest::FSettingsScope::Get().FreeDistance);
	S.Leave(0.5f, FVector(1000.0, 0.0, 0.0));
	TestEqual(TEXT("Far away there is a new one"), S.Amounts(), TArray<float>({1.f, 0.25f, 0.5f}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScrapPilesLargeTest, "TypicalShooter.Scrap.Piles.MoreThanOnePileIsSeveral", ShootingTest::Flags)
bool FScrapPilesLargeTest::RunTest(const FString& Parameters)
{
	const ScrapTest::FScene S;
	S.Leave(2.5f);
	TestEqual(TEXT("Several piles"), S.Amounts(), TArray<float>({1.f, 1.f, 0.5f}));
	TestEqual(TEXT("Nothing is lost"), S.Total(), 2.5f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScrapPilesFreePlaceTest, "TypicalShooter.Scrap.Piles.RestStaysOnAFreePlace", ShootingTest::Flags)
bool FScrapPilesFreePlaceTest::RunTest(const FString& Parameters)
{
	const ScrapTest::FScene S;
	S.Leave(1.f);
	S.Leave(1.f, FVector(70.0, 0.0, 0.0));
	S.Leave(0.5f, FVector(0.0, -20.0, 0.0));
	const TArray<AScrapPile*> Piles = S.Scrap().GetPiles();
	if (TestEqual(TEXT("Full piles take nothing more"), Piles.Num(), 3))
	{
		TestEqual(TEXT("On a free place the scrap stays where it fell"), Piles[1]->GetActorLocation().X, 70.0, 1.0);
		TestTrue(TEXT("On another pile it does not"), FVector::Dist(Piles[2]->GetActorLocation(), Piles[0]->GetActorLocation()) > 50.0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScrapPilesHeapsOfOneTest, "TypicalShooter.Scrap.Piles.HeapsOfOneBodyMayTouch", ShootingTest::Flags)
bool FScrapPilesHeapsOfOneTest::RunTest(const FString& Parameters)
{
	const ScrapTest::FScene S;
	const double Near = 0.5 * ScrapTest::FSettingsScope::Get().FreeDistance;
	const TArray<FVector> Places = {FVector(0.0, 0.0, 50.0), FVector(Near, 0.0, 50.0), FVector(0.0, Near, 50.0)};
	TestTrue(TEXT("They fall on the floor"), S.Scrap().LeaveHeaps(3.f, Places, 0.0));
	const TArray<AScrapPile*> Heaps = S.Scrap().GetPiles();
	if (TestEqual(TEXT("A full heap at every place"), S.Amounts(), TArray<float>({1.f, 1.f, 1.f})))
	{
		for (int32 Index = 0; Index < Places.Num(); ++Index)
		{
			TestTrue(FString::Printf(TEXT("Heap %d lies right there"), Index), FVector::Dist2D(Heaps[Index]->GetActorLocation(), Places[Index]) < 1.0);
		}
	}
	S.Scrap().LeaveHeaps(1.f, {FVector(-Near, 0.0, 50.0)}, 0.0);
	TestTrue(TEXT("Scrap of another body goes aside"), FVector::Dist2D(S.Scrap().GetPiles().Last()->GetActorLocation(), Places[0]) > Near + 1.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScrapPilesWallTest, "TypicalShooter.Scrap.Piles.RestStaysInTheRoom", ShootingTest::Flags)
bool FScrapPilesWallTest::RunTest(const FString& Parameters)
{
	const ScrapTest::FScene S;
	EnemiesTest::SpawnFloor(S.F, FVector(10.0, 1000.0, 200.0))->SetActorLocation(FVector(60.0, 0.0, 100.0)); // a wall
	for (int32 Index = 0; Index < 4; ++Index)
	{
		S.Leave(1.f);
	}
	for (const AScrapPile* Pile : S.Scrap().GetPiles())
	{
		TestTrue(TEXT("No pile behind the wall"), Pile->GetActorLocation().X < 50.0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScrapPilesLimitTest, "TypicalShooter.Scrap.Piles.OldestGoesAway", ShootingTest::Flags)
bool FScrapPilesLimitTest::RunTest(const FString& Parameters)
{
	const ScrapTest::FScene S;
	ScrapTest::FSettingsScope::Get().MaxPiles = 2;
	S.Leave(0.25f);
	S.Leave(0.5f, FVector(300.0, 0.0, 0.0));
	S.Leave(0.75f, FVector(600.0, 0.0, 0.0));
	TestEqual(TEXT("The two newest lie"), S.Amounts(), TArray<float>({0.5f, 0.75f}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScrapPilesNoFloorTest, "TypicalShooter.Scrap.Piles.NoFloorNoPile", ShootingTest::Flags)
bool FScrapPilesNoFloorTest::RunTest(const FString& Parameters)
{
	const ScrapTest::FScene S;
	TestFalse(TEXT("The floor is too far down"), S.Leave(0.5f, FVector(0.0, 0.0, 2000.0)));
	TestFalse(TEXT("Nothing falls"), S.Leave(0.f));
	TestEqual(TEXT("No pile"), S.Amounts().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScrapPilesTakeTest, "TypicalShooter.Scrap.Piles.TakenAwayIsLess", ShootingTest::Flags)
bool FScrapPilesTakeTest::RunTest(const FString& Parameters)
{
	const ScrapTest::FScene S;
	S.Leave(0.75f);
	AScrapPile* Pile = S.Scrap().GetPiles()[0];
	TestEqual(TEXT("As much as wanted"), Pile->Take(0.25f), 0.25f);
	TestEqual(TEXT("The rest lies"), S.Amounts(), TArray<float>{0.5f});
	TestEqual(TEXT("It is seen"), ScrapTest::SeenPieces(*Pile).Num(), 4);
	TestEqual(TEXT("No more than there is"), Pile->Take(3.f), 0.5f);
	TestEqual(TEXT("The empty pile is gone"), S.Amounts().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScrapPilesSizeTest, "TypicalShooter.Scrap.Piles.MoreScrapIsMorePieces", ShootingTest::Flags)
bool FScrapPilesSizeTest::RunTest(const FString& Parameters)
{
	const ScrapTest::FScene S;
	S.Leave(0.25f);
	const AScrapPile& Pile = *S.Scrap().GetPiles()[0];
	TestEqual(TEXT("A quarter"), ScrapTest::SeenPieces(Pile).Num(), 2);
	TestTrue(TEXT("What fell apart here lies as it fell"), ScrapTest::SeenPieces(Pile).Contains(FVector(10.0, 0.0, 10.0)));
	S.Leave(0.75f);
	TestEqual(TEXT("A full one"), ScrapTest::SeenPieces(Pile).Num(), 8);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScrapPilesSlideTest, "TypicalShooter.Scrap.Piles.PiecesSlideIntoThePile", ShootingTest::Flags)
bool FScrapPilesSlideTest::RunTest(const FString& Parameters)
{
	const ScrapTest::FScene S;
	S.Leave(0.5f);
	S.F.Tick(0.1f);
	S.Leave(0.5f, FVector(0.0, 90.0, 0.0));
	const AScrapPile& Pile = *S.Scrap().GetPiles()[0];
	const auto CountOutside = [&Pile]()
	{
		return ScrapTest::SeenPieces(Pile).FilterByPredicate([](const FVector& Place) { return Place.Y > 45.0; }).Num();
	};
	TestEqual(TEXT("The new pieces start where they fell"), CountOutside(), 4);
	for (int32 Step = 0; Step < 7; ++Step)
	{
		S.F.Tick(0.05f);
	}
	const int32 Halfway = CountOutside();
	TestTrue(FString::Printf(TEXT("They move one after another, %d still outside"), Halfway), Halfway > 0 && Halfway < 4);
	for (int32 Step = 0; Step < 4; ++Step)
	{
		S.F.Tick(0.1f);
	}
	TArray<FVector> Places = ScrapTest::SeenPieces(Pile);
	for (const FScrapPiece& Piece : S.Scope.Shape->Pieces)
	{
		TestTrue(TEXT("Every piece lies in its place"), Places.ContainsByPredicate([&Piece](const FVector& Place) { return Place.Equals(Piece.Lies.GetLocation(), 0.1); }));
	}
	TestFalse(TEXT("A pile at rest costs nothing"), Pile.GetPieces()->IsComponentTickEnabled());
	return true;
}

namespace ScrapPilesTest
{
	/** What is seen of Mesh from close by, as it lies: a turned box of the whole mesh is larger. */
	static FBox SeenBox(const UStaticMesh& Mesh, const FTransform& Lies)
	{
		FBox Box(ForceInit);
		const FPositionVertexBuffer& Points = Mesh.GetRenderData()->LODResources[0].VertexBuffers.PositionVertexBuffer;
		for (uint32 Index = 0; Index < Points.GetNumVertices(); ++Index)
		{
			Box += Lies.TransformPosition(FVector(Points.VertexPosition(Index)));
		}
		return Box;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScrapPilesProjectTest, "TypicalShooter.Scrap.Piles.ProjectPileIsValid", ShootingTest::Flags)
bool FScrapPilesProjectTest::RunTest(const FString& Parameters)
{
	const UScrapSettings& Settings = *GetDefault<UScrapSettings>();
	TestTrue(TEXT("Every number is set"), Settings.MaxPiles > 0 && Settings.FloorReach > 0.f && Settings.MergeDistance > 0.f && Settings.ScatterDistance > 0.f && Settings.ScatterTries > 0
		&& Settings.Room > 0.f && Settings.StepHeight > 0.f && Settings.RoomTries > 0);
	const UClass* Class = Settings.PileClass.LoadSynchronous();
	const UScrapPileShape* Shape = Class ? Class->GetDefaultObject<AScrapPile>()->GetPieces()->Shape.Get() : nullptr;
	if (!TestNotNull(TEXT("The pile has a shape"), Shape))
	{
		return false;
	}
#if WITH_EDITOR
	FDataValidationContext Context;
	TestTrue(TEXT("The pile is valid"), Class->GetDefaultObject<AScrapPile>()->IsDataValid(Context) != EDataValidationResult::Invalid);
	TestTrue(TEXT("The shape is valid"), Shape->IsDataValid(Context) != EDataValidationResult::Invalid);
#endif
	FBox Before(ForceInit);
	for (const float Amount : {0.25f, 0.5f, 1.f})
	{
		FBox Size(ForceInit);
		for (int32 Index = 0; Index < Shape->CountPieces(Amount); ++Index)
		{
			Size += ScrapPilesTest::SeenBox(*Shape->Pieces[Index].Mesh, Shape->Pieces[Index].Lies);
		}
		TestTrue(FString::Printf(TEXT("It lies on the floor, %.1f cm"), Size.Min.Z), FMath::Abs(Size.Min.Z) < 1.0);
		TestTrue(FString::Printf(TEXT("%.2f of a pile is larger than less of it"), Amount), !Before.IsValid || (Size.GetSize().Z > Before.GetSize().Z && Size.GetSize().Size2D() > Before.GetSize().Size2D()));
		Before = Size;
	}
	return true;
}

#endif
