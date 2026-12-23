// Tests for the grey box tile prefab (LevelGeneration, iteration 11).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
#include "LevelGen/LevelGenSettings.h"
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

#endif
