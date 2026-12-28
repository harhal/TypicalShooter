// Tests that chamfer walls in a built level keep a pawn out of the cut corners of corridors and off the sides of ramps
// (LevelStructures R1, R2).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelBiomeTestFixture.h"
#include "ChamferTestContent.h"
#include "ShootingTestFixture.h"
#include "Engine/StaticMeshActor.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"

namespace LevelRoomsChamfersBlockTest
{
	constexpr float CapsuleRadius = 34.f;
	constexpr float CapsuleHalfHeight = 88.f;

	ULevelBiome* MakeBiome()
	{
		return LevelBiomeTest::MakeBiome(LevelBiomeTest::MakeSet({{ELevelTileRole::ChamferCorner, TSoftClassPtr<ALevelTileActor>(ChamferTestContent::GetPlain())}, {ELevelTileRole::ChamferHalf, TSoftClassPtr<ALevelTileActor>(ChamferTestContent::GetPlain())}}));
	}

	/** A corridor cell open on exactly two opposite faces (a straight strip) and one of these faces. */
	bool FindStraightCell(const FLevelRoomLayout& Layout, const TArray<FLevelRoomPiece>& Pieces, FLevelCell& OutCell, int32& OutAxis)
	{
		for (const FLevelRoomPiece& Piece : Pieces)
		{
			if (Piece.Kind != ELevelRoomPieceKind::Chamfer || Piece.Layers != 1)
			{
				continue;
			}
			// Both are the long chords: a cell with another pair of chamfers is not a straight strip.
			const TArray<FLevelRoomPiece> OfCell = Pieces.FilterByPredicate([&Piece](const FLevelRoomPiece& Other)
			{
				return Other.Kind == ELevelRoomPieceKind::Chamfer && Other.Cell == Piece.Cell;
			});
			const int32 Count = OfCell.FilterByPredicate([](const FLevelRoomPiece& Other)
			{
				return FMath::IsNearlyEqual((Other.Chamfer.End - Other.Chamfer.Start).Size(), UE_SQRT_3, 1e-3);
			}).Num() == OfCell.Num() ? OfCell.Num() : 0;
			const FVector2D Along = Piece.Chamfer.End - Piece.Chamfer.Start;
			if (Count == 2 && FMath::IsNearlyEqual(Along.Size(), UE_SQRT_3, 1e-3))
			{
				OutCell = Piece.Cell;
				// A chord from corner K to K + 2 runs at yaw 60 K + 180: rounded, Axis is one of the two open faces.
				const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(Along.Y, Along.X));
				OutAxis = FMath::RoundToInt((Yaw + 360.0) / 60.0) % HexFaces::Num;
				return true;
			}
		}
		return false;
	}

	/** A capsule sweep from Start towards Target; the distance to the first blocking hit, or a big number. */
	double SweepDistance(UWorld& World, const FVector& Start, const FVector& Target)
	{
		FHitResult Hit;
		const bool bHit = World.SweepSingleByChannel(Hit, Start, Target, FQuat::Identity, ECC_Pawn,
			FCollisionShape::MakeCapsule(CapsuleRadius, CapsuleHalfHeight));
		return bHit ? Hit.Distance : TNumericLimits<double>::Max();
	}

	FVector Flat(const FVector2D& Point, const double Scale) { return FVector(Point.X * Scale, Point.Y * Scale, 0.0); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsChamfersBlockTest, "TypicalShooter.LevelRooms.ChamfersBlock",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelRoomsChamfersBlockTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsChamfersBlockTest;
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	ALevelRoomsBuilder* Builder = LevelParamsTest::SpawnBuilder(World);
	Builder->Biome = MakeBiome();
	Builder->Seed = 7;
	Builder->bGenerateOnBeginPlay = true;
	Builder->FinishSpawning(FTransform::Identity);
	const FLevelRoomLayout& Layout = Builder->GetLayout();
	const TArray<FLevelRoomPiece> Pieces = LevelRoomPieces::Collect(Layout);
	const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	const double Circumradius = Geometry.TileSize / UE_SQRT_3;
	const FVector Up(0.0, 0.0, CapsuleHalfHeight + 20.0);

	FLevelCell Cell;
	int32 Axis = 0;
	if (TestTrue(TEXT("The level has a straight corridor cell"), FindStraightCell(Layout, Pieces, Cell, Axis)))
	{
		const FVector Center = Geometry.GetCellLocation(Cell) + Up;
		// Faces Axis and Axis + 3 are open, corners Axis + 1 and Axis + 4 are cut off.
		for (const int32 Corner : {Axis + 1, Axis + 4})
		{
			const FVector Target = Center + Flat(LevelCorridorOutline::GetCorner(Corner), Circumradius * 0.9);
			TestTrue(FString::Printf(TEXT("%s: the cut corner %d is walled off"), *Cell.ToString(), Corner % HexFaces::Num),
				SweepDistance(World, Center, Target) < Circumradius * 0.5);
		}
		const double Yaw = FMath::DegreesToRadians(60.0 * Axis);
		const FVector Along = FVector(FMath::Cos(Yaw), FMath::Sin(Yaw), 0.0) * (Geometry.TileSize * 0.5 - CapsuleRadius - 30.0);
		TestTrue(FString::Printf(TEXT("%s: the strip is free towards its open face"), *Cell.ToString()), SweepDistance(World, Center, Center + Along) > 1e6);
	}

	const FLevelRoomPiece* Ramp = Pieces.FindByPredicate([](const FLevelRoomPiece& Piece) { return Piece.Kind == ELevelRoomPieceKind::Ramp; });
	if (TestNotNull(TEXT("The level has stairs"), Ramp))
	{
		// Above the upper floor, beside the ramp: the two layer chamfers close the corners of the upper cell too.
		const int32 Uphill = static_cast<int32>(Ramp->Dir);
		const FVector Above = Geometry.GetCellLocation(Ramp->Cell) + FVector(0.0, 0.0, Geometry.LayerHeight) + Up;
		for (const int32 Corner : {Uphill + 1, Uphill + 4})
		{
			const FVector Target = Above + Flat(LevelCorridorOutline::GetCorner(Corner), Circumradius * 0.9);
			TestTrue(FString::Printf(TEXT("%s: beside the ramp, corner %d is walled off upstairs"), *Ramp->Cell.ToString(), Corner % HexFaces::Num),
				SweepDistance(World, Above, Target) < Circumradius * 0.5);
		}
	}
	return true;
}

#endif
