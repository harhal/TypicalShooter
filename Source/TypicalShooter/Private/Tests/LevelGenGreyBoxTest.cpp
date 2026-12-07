// Tests for the grey box tile / edge prefabs (LevelGeneration, iteration 11).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "NavLinkComponent.h"
#include "ShootingTestFixture.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/GreyBox/LevelGreyEdge.h"
#include "LevelGen/GreyBox/LevelGreyTile.h"

namespace LevelGenGreyBoxTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** Floor height under (X, Y), or no value if nothing is hit. */
	TOptional<double> FloorAt(UWorld& World, const double X, const double Y)
	{
		FHitResult Hit;
		if (World.LineTraceSingleByChannel(Hit, FVector(X, Y, 2000.0), FVector(X, Y, -2000.0), ECC_Visibility))
		{
			return Hit.ImpactPoint.Z;
		}
		return {};
	}

	bool Near(const TOptional<double>& Value, const double Expected)
	{
		return Value.IsSet() && FMath::IsNearlyEqual(Value.GetValue(), Expected, 5.0);
	}

	FVector2D Polar(const double Radius, const double Degrees)
	{
		return FVector2D(Radius * FMath::Cos(FMath::DegreesToRadians(Degrees)), Radius * FMath::Sin(FMath::DegreesToRadians(Degrees)));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenGreyTileTest, "TypicalShooter.LevelGen.GreyBox.TileFloor", LevelGenGreyBoxTest::Flags)
bool FLevelGenGreyTileTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenGreyBoxTest;
	ShootingTest::FWorldFixture Fixture;
	const ULevelGenSettings* Settings = GetDefault<ULevelGenSettings>();
	const double Apothem = Settings->TileSize / 2.0;
	const double Circumradius = Settings->TileSize / FMath::Sqrt(3.0);

	ALevelGreyTile* Tile = Fixture.World->SpawnActorDeferred<ALevelGreyTile>(ALevelGreyTile::StaticClass(), FTransform::Identity);
	Tile->FaceRise = {1, 0, 0, 0, 0, 0};
	Tile->FinishSpawning(FTransform::Identity);

	TestTrue(TEXT("Floor at the centre"), Near(FloorAt(*Fixture.World, 0.0, 0.0), 0.0));
	for (const double Corner : {90.0, 150.0, 210.0, 270.0})
	{
		const FVector2D Point = Polar(Circumradius * 0.95, Corner);
		TestTrue(*FString::Printf(TEXT("Floor near the corner at %.0f"), Corner), Near(FloorAt(*Fixture.World, Point.X, Point.Y), 0.0));
	}
	const FVector2D Outside = Polar(Circumradius * 1.08, 150.0);
	TestFalse(TEXT("Nothing outside the hex"), FloorAt(*Fixture.World, Outside.X, Outside.Y).IsSet());

	TestTrue(TEXT("Ramp rises towards the raised face"), Near(FloorAt(*Fixture.World, Apothem * 0.5, 0.0), Settings->HeightStep * 0.5));
	TestTrue(TEXT("Ramp reaches the raised face's level at the edge"), Near(FloorAt(*Fixture.World, Apothem * 0.97, 0.0), Settings->HeightStep * 0.97));

	Tile->SetActorRotation(FRotator(0.f, 120.f, 0.f));
	const FVector2D Turned = Polar(Apothem * 0.5, 120.0);
	TestTrue(TEXT("The ramp turns with the actor"), Near(FloorAt(*Fixture.World, Turned.X, Turned.Y), Settings->HeightStep * 0.5));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenGreyEdgeTest, "TypicalShooter.LevelGen.GreyBox.EdgePieces", LevelGenGreyBoxTest::Flags)
bool FLevelGenGreyEdgeTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenGreyBoxTest;
	ShootingTest::FWorldFixture Fixture;
	const ULevelGenSettings* Settings = GetDefault<ULevelGenSettings>();

	ALevelGreyEdge* Wall = Fixture.World->SpawnActorDeferred<ALevelGreyEdge>(ALevelGreyEdge::StaticClass(), FTransform::Identity);
	Wall->WallHeight = 300.f;
	Wall->FinishSpawning(FTransform::Identity);
	FHitResult Hit;
	TestTrue(TEXT("A wall blocks the face"), Fixture.World->LineTraceSingleByChannel(Hit, FVector(-200.0, 0.0, 150.0), FVector(200.0, 0.0, 150.0), ECC_Visibility));
	TestFalse(TEXT("A wall ends at its height"), Fixture.World->LineTraceSingleByChannel(Hit, FVector(-200.0, 0.0, 320.0), FVector(200.0, 0.0, 320.0), ECC_Visibility));
	TestNull(TEXT("A wall has no nav link"), Wall->FindComponentByClass<UNavLinkComponent>());
	Wall->Destroy();

	const FTransform Aside(FVector(0.0, -5000.0, 0.0));
	ALevelGreyEdge* Gate = Fixture.World->SpawnActorDeferred<ALevelGreyEdge>(ALevelGreyEdge::StaticClass(), Aside);
	Gate->WallHeight = 600.f;
	Gate->Doorway = FVector2D(200.0, 300.0);
	Gate->FinishSpawning(Aside);
	TestFalse(TEXT("The doorway is open"), Fixture.World->LineTraceSingleByChannel(Hit, FVector(-200.0, -5000.0, 150.0), FVector(200.0, -5000.0, 150.0), ECC_Visibility));
	TestTrue(TEXT("Wall beside the doorway"), Fixture.World->LineTraceSingleByChannel(Hit, FVector(-200.0, -5000.0 + 180.0, 150.0), FVector(200.0, -5000.0 + 180.0, 150.0), ECC_Visibility));
	TestTrue(TEXT("Wall above the doorway"), Fixture.World->LineTraceSingleByChannel(Hit, FVector(-200.0, -5000.0, 400.0), FVector(200.0, -5000.0, 400.0), ECC_Visibility));
	Gate->Destroy();

	const FTransform Away(FVector(0.0, 5000.0, 0.0));
	ALevelGreyEdge* Ledge = Fixture.World->SpawnActorDeferred<ALevelGreyEdge>(ALevelGreyEdge::StaticClass(), Away);
	Ledge->LedgeRise = Settings->HeightStep;
	Ledge->FinishSpawning(Away);
	const TOptional<double> Step = FloorAt(*Fixture.World, 60.0, 5000.0);
	TestTrue(TEXT("Steps on the lower side (+X) lead up to the ledge"), Step.IsSet() && Step.GetValue() > 10.0 && Step.GetValue() < Settings->HeightStep);

	const UNavLinkComponent* Link = Ledge->FindComponentByClass<UNavLinkComponent>();
	TestTrue(TEXT("A ledge has a drop nav link"), Link && Link->Links.Num() == 1);
	if (Link && Link->Links.Num() == 1)
	{
		const FNavigationLink& Drop = Link->Links[0];
		TestTrue(TEXT("Link starts on the higher side (-X), on its floor"), Drop.Left.X < 0.0 && FMath::IsNearlyEqual(Drop.Left.Z, static_cast<double>(Settings->HeightStep), 1.0));
		TestTrue(TEXT("Link ends on the lower floor (+X)"), Drop.Right.X > 0.0 && FMath::IsNearlyZero(Drop.Right.Z, 1.0));
		TestEqual(TEXT("Drop only"), Drop.Direction.GetValue(), ENavLinkDirection::LeftToRight);
	}
	return true;
}

#endif
