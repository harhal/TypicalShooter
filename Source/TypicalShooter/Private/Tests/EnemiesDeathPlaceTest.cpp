// The pile of a robot lies where the robot fell, not where it stood, and never behind a wall or past an edge
// (Docs/Features/DeathEffects.md R8), in the hand-edited blueprints.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Enemies/EnemyDeathComponent.h"
#include "Scrap/ScrapPile.h"
#include "Scrap/ScrapPileSubsystem.h"
#include "Tests/EnemiesDeathPartsLook.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"

namespace EnemiesDeathPlaceTest
{
	/** The robot dies in the middle of a floor that reaches Floor cm to every side; where its pile lies, from where it stood. */
	struct FDeath
	{
		const ShootingTest::FWorldFixture F{true};
		FVector Pile = FVector::ZeroVector;
		/** Farthest piece of the body from the middle of the pile at the end, over the floor, cm. */
		double Spread = 0.0;
		bool bLeft = false;

		FDeath(UClass* Class, const double Floor, const TFunctionRef<void(const ShootingTest::FWorldFixture&)> Build)
		{
			EnemiesTest::SpawnFloor(F, FVector(Floor, Floor, 10.0));
			Build(F);
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			AEnemyCharacter* Robot = F.World->SpawnActor<AEnemyCharacter>(Class, FVector(0.0, 0.0, 100.0), FRotator::ZeroRotator, Params);
			F.Tick(0.5f);
			const FVector Stood = Robot->GetActorLocation();
			EnemiesTest::Hit(Robot, 100000.f);
			F.Tick(Robot->GetLifeSpan() - 0.05f);
			const TArray<FVector> Fell = EnemiesDeathPartsTest::PlacesOfPieces(*Robot);
			F.Tick(0.3f);
			const TArray<AScrapPile*> Piles = F.World->GetSubsystem<UScrapPileSubsystem>()->GetPiles();
			bLeft = Piles.Num() == 1;
			Pile = bLeft ? Piles[0]->GetActorLocation() - FVector(Stood.X, Stood.Y, 0.0) : FVector::ZeroVector;
			for (const FVector& Piece : Fell)
			{
				Spread = FMath::Max(Spread, FVector::Dist2D(Piece, Pile));
			}
		}
	};

	/** A wall 300 cm high across Direction, its face Distance cm from the robot. */
	void BuildWall(const ShootingTest::FWorldFixture& F, const FVector& Direction, const double Distance)
	{
		AActor* Wall = EnemiesTest::SpawnFloor(F, FVector(10.0, 1000.0, 150.0));
		Wall->SetActorLocationAndRotation(Direction * (Distance + 10.0) + FVector(0.0, 0.0, 150.0), Direction.Rotation());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesDeathPlaceTest, "TypicalShooter.Enemies.Death.PileLiesWhereItFell", ShootingTest::Flags)
bool FEnemiesDeathPlaceTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesDeathPlaceTest;
	/** A pile is about this wide from its middle, cm. */
	constexpr double Half = 45.0;
	UClass* Class = EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Enforcer);
	if (!TestNotNull(TEXT("Enforcer"), Class))
	{
		return false;
	}
	const FDeath Open(Class, 5000.0, [](const ShootingTest::FWorldFixture&) {});
	const FVector Way = Open.Pile.GetSafeNormal2D();
	TestTrue(FString::Printf(TEXT("It falls over, its pile is not where it stood (%.0f cm)"), Open.Pile.Size2D()), Open.bLeft && Open.Pile.Size2D() > 50.0);
	TestTrue(FString::Printf(TEXT("Its pieces came to lie in the pile (%.0f cm)"), Open.Spread), Open.Spread < Half);

	const FDeath Walled(Class, 5000.0, [&Way](const ShootingTest::FWorldFixture& F) { BuildWall(F, Way, 70.0); });
	const double ToWall = 70.0 - (Walled.Pile | Way);
	TestTrue(FString::Printf(TEXT("By a wall the pile lies before it (%.0f cm)"), ToWall), Walled.bLeft && ToWall > 30.0);
	TestTrue(FString::Printf(TEXT("And its pieces with it (%.0f cm)"), Walled.Spread), Walled.Spread < Half);

	const FDeath Edge(Class, 70.0, [](const ShootingTest::FWorldFixture&) {});
	TestTrue(FString::Printf(TEXT("At an edge the pile lies on the floor (%s)"), *Edge.Pile.ToCompactString()),
		Edge.bLeft && Edge.Pile.GetAbs().X < 50.0 && Edge.Pile.GetAbs().Y < 50.0 && FMath::Abs(Edge.Pile.Z) < 1.0);
	TestTrue(FString::Printf(TEXT("And its pieces do not hang in the air (%.0f cm)"), Edge.Spread), Edge.Spread < Half);
	return true;
}

#endif
