// Niches are variants of the corridors' chamfers (BiomeSettings R20): open towards the corridor, inside their cell, and the
// triggers and mechanisms of the corridors' puzzles stand in them at their own size. Bare world.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "EngineUtils.h"
#include "RunBuildTestFixture.h"
#include "Hex/HexFaces.h"
#include "LevelGen/GreyBox/LevelGreyChamferNiche.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleTrigger.h"

namespace PuzzleSlotsChamferNichesTest
{
	/** Distance from the cell's centre to the farthest face plane Point is beyond or near. */
	double GetFaceDistance(const FVector& Local)
	{
		double Farthest = 0.0;
		for (int32 Face = 0; Face < HexFaces::Num; ++Face)
		{
			Farthest = FMath::Max(Farthest, FVector::DotProduct(Local, FRotator(0.0, 60.0 * Face, 0.0).Vector()));
		}
		return Farthest;
	}

	ALevelRoomsBuilder* Build(UWorld& World, const ULevelBiome& Biome, const int32 Seed, const EArenaPuzzleKind Kind)
	{
		ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Biome = &Biome;
		Builder->Seed = Seed;
		Builder->Rooms.RewardRoomCount = {3, 3};
		Builder->Rooms.Puzzles.SecretRoom.Kinds = {{Kind, 1.f}};
		Builder->FinishSpawning(FTransform::Identity);
		return Builder;
	}

	/** Object stands on the sill of a niche, not stretched with the chamfer. */
	void CheckInNiche(FAutomationTestBase& Test, UWorld& World, const AActor& Object)
	{
		bool bFound = false;
		for (TActorIterator<ALevelGreyChamferNiche> It(&World); It && !bFound; ++It)
		{
			const FVector Offset = It->GetActorQuat().UnrotateVector(Object.GetActorLocation() - It->GetActorLocation());
			bFound = FMath::Abs(Offset.Y) < 1.0 && FMath::Abs(Offset.X) < 50.0 && FMath::IsNearlyEqual(Offset.Z, ALevelGreyChamferNiche::Sill, 1.0);
		}
		Test.TestTrue(Object.GetClass()->GetName() + TEXT(" stands in a niche"), bFound);
		Test.TestTrue(Object.GetClass()->GetName() + TEXT(" keeps its size"), Object.GetActorScale3D().Equals(FVector::OneVector, 0.001));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuzzleSlotsChamferNicheShapeTest, "TypicalShooter.PuzzleSlots.ChamferNicheShape", RunBuildTest::Flags)
bool FPuzzleSlotsChamferNicheShapeTest::RunTest(const FString& Parameters)
{
	using namespace PuzzleSlotsChamferNichesTest;
	ShootingTest::FWorldFixture Fixture(true);
	const FLevelRoomGeometry Geometry;
	const FVector Centre = Geometry.GetCellLocation(FLevelCell(0, 0, 0));
	// A dead end / straight corridor, a sharp and a wide turn: long and short chamfers.
	for (const int32 Mask : {1 << 0, (1 << 0) | (1 << 3), (1 << 0) | (1 << 1), (1 << 0) | (1 << 2)})
	{
		for (const FLevelChamfer& Chamfer : LevelCorridorOutline::GetChamfers(Mask))
		{
			const FString What = FString::Printf(TEXT("Mask %d, %.2f long"), Mask, (Chamfer.End - Chamfer.Start).Size());
			const FTransform Transform = Geometry.GetChamferTransform(FLevelCell(0, 0, 0), Chamfer, 1);
			ALevelGreyChamferNiche* Niche = Fixture.World->SpawnActor<ALevelGreyChamferNiche>(ALevelGreyChamferNiche::StaticClass(), Transform);
			const FVector Forward = Transform.GetRotation().GetForwardVector();
			// From the corridor to the niche's slot nothing is in the way; beside the niche is the wall.
			FHitResult Hit;
			const FVector Slot = Transform.GetLocation() - Forward * 15.0 + FVector(0.0, 0.0, 120.0);
			TestFalse(What + TEXT(": the niche is open"), Fixture.World->LineTraceSingleByChannel(Hit, Slot + Forward * 150.0, Slot, ECC_Visibility));
			TestTrue(What + TEXT(": closed at its back"), Fixture.World->LineTraceSingleByChannel(Hit, Slot, Slot - Forward * 80.0, ECC_Visibility));
			const FVector Side = Transform.GetRotation().GetRightVector() * 110.0;
			TestTrue(What + TEXT(": a wall beside it"), Fixture.World->LineTraceSingleByChannel(Hit, Slot + Side + Forward * 150.0, Slot + Side, ECC_Visibility));
			// What sticks out behind the chamfer stays on this side of the hex walls' far faces.
			for (const double Y : {-ALevelGreyChamferNiche::Width / 2.0 - 10.0, ALevelGreyChamferNiche::Width / 2.0 + 10.0})
			{
				const FVector Back = Transform.GetLocation() + Transform.GetRotation().RotateVector(FVector(-ALevelGreyChamferNiche::Depth - 4.0, Y, 0.0));
				TestTrue(What + TEXT(": inside the cell"), GetFaceDistance(Back - Centre) < Geometry.TileSize / 2.0);
			}
			Niche->Destroy();
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuzzleSlotsChamferNichesTest, "TypicalShooter.PuzzleSlots.ChamferNiches", RunBuildTest::Flags)
bool FPuzzleSlotsChamferNichesTest::RunTest(const FString& Parameters)
{
	using namespace PuzzleSlotsChamferNichesTest;
	ShootingTest::FWorldFixture Fixture(true);
	const ULevelBiome* Biome = RunBuildTest::MakeBiome();
	LevelBiomeTest::ReplaceTile(LevelBiomeTest::GetCorridorStyle(*Biome), ELevelTileRole::Chamfer, ALevelGreyChamferNiche::StaticClass());
	int32 Triggers = 0;
	int32 Mechanisms = 0;
	for (int32 Seed = 1; Seed <= 8; ++Seed)
	{
		for (const EArenaPuzzleKind Kind : {EArenaPuzzleKind::PressAllButtons, EArenaPuzzleKind::PowerMechanisms})
		{
			ALevelRoomsBuilder* Builder = Build(*Fixture.World, *Biome, Seed, Kind);
			const FLevelRoomLayout& Layout = Builder->GetLayout();
			for (int32 Index = 0; Index < Builder->GetPuzzles().Num(); ++Index)
			{
				const AArenaPuzzle* Puzzle = Builder->GetPuzzles()[Index];
				if (!Puzzle || !Layout.Blocks[Layout.Puzzles[Index].Block].IsCorridor())
				{
					continue;
				}
				for (const AArenaPuzzleTrigger* Trigger : Puzzle->Triggers)
				{
					++Triggers;
					CheckInNiche(*this, *Fixture.World, *Trigger);
				}
				for (const ALevelMechanism* Mechanism : Puzzle->Mechanisms)
				{
					++Mechanisms;
					CheckInNiche(*this, *Fixture.World, *Mechanism);
				}
			}
			Builder->Destroy();
		}
	}
	TestTrue(TEXT("Corridor puzzles with buttons and with mechanisms seen"), Triggers > 0 && Mechanisms > 0);
	return true;
}

#endif
