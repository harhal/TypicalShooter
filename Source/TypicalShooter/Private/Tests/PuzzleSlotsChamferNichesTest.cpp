// Niches are variants of the corridors' chamfers (BiomeSettings R20): open towards the corridor, inside their cell, and the
// triggers and mechanisms of the corridors' puzzles stand in them at their own size. Bare world.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "EngineUtils.h"
#include "LevelParamsTestDefaults.h"
#include "RunBuildTestFixture.h"
#include "Hex/HexFaces.h"
#include "ChamferTestContent.h"
#include "Components/StaticMeshComponent.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Tiles/LevelChamferNiche.h"
#include "LevelGen/Tiles/LevelSlotComponent.h"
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
		ALevelRoomsBuilder* Builder = LevelParamsTest::SpawnBuilder(World);
		Builder->Biome = &Biome;
		Builder->Seed = Seed;
		Builder->Rooms.RewardRoomCount = {3, 3};
		Builder->Rooms.Puzzles.RewardRoom.Kinds = {{Kind, 1.f}};
		Builder->FinishSpawning(FTransform::Identity);
		return Builder;
	}

	/** Corners of the parts Actor shows, in its unscaled frame. */
	TArray<FVector> GetCorners(const AActor& Actor)
	{
		const FTransform Frame(Actor.GetActorQuat(), Actor.GetActorLocation());
		TArray<FVector> Corners;
		Actor.ForEachComponent<UStaticMeshComponent>(false, [&](const UStaticMeshComponent* Part)
		{
			if (Part->GetVisibleFlag())
			{
				const FBox Box = Part->CalcBounds(Part->GetComponentTransform().GetRelativeTransform(Frame)).GetBox();
				FVector Vertices[8];
				Box.GetVertices(Vertices);
				Corners.Append(Vertices, UE_ARRAY_COUNT(Vertices));
			}
		});
		return Corners;
	}

	/** Object stands on the sill of a niche, not stretched with the chamfer. */
	void CheckInNiche(FAutomationTestBase& Test, UWorld& World, const AActor& Object)
	{
		bool bFound = false;
		for (TActorIterator<ALevelChamferNiche> It(&World); It && !bFound; ++It)
		{
			const ULevelSlotComponent* Slot = It->FindComponentByClass<ULevelSlotComponent>();
			bFound = Slot && It->HasNiche() && Slot->GetComponentLocation().Equals(Object.GetActorLocation(), 1.0);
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
	const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	const FVector Centre = Geometry.GetCellLocation(FLevelCell(0, 0, 0));
	double NicheWidth = 0.0;
	// A dead end / straight corridor, a sharp and a wide turn: long and short chamfers.
	for (const int32 Mask : {1 << 0, (1 << 0) | (1 << 3), (1 << 0) | (1 << 1), (1 << 0) | (1 << 2)})
	{
		for (const FLevelChamfer& Chamfer : LevelCorridorOutline::GetChamfers(Mask))
		{
			const FString What = FString::Printf(TEXT("Mask %d, %.2f long"), Mask, (Chamfer.End - Chamfer.Start).Size());
			const FTransform Transform = Geometry.GetChamferTransform(FLevelCell(0, 0, 0), Chamfer, 0);
			ALevelChamferNiche* Niche = Fixture.World->SpawnActor<ALevelChamferNiche>(ChamferTestContent::GetNiche(), Transform);
			if (!TestTrue(What + TEXT(": has its niche"), Niche && Niche->HasNiche()))
			{
				return false;
			}
			const FVector Forward = Transform.GetRotation().GetForwardVector();
			// From the corridor to the niche's slot nothing is in the way; beside the niche is the wall.
			FHitResult Hit;
			const FVector Slot = Transform.GetLocation() - Forward * 15.0 + FVector(0.0, 0.0, 120.0);
			TestFalse(What + TEXT(": the niche is open"), Fixture.World->LineTraceSingleByChannel(Hit, Slot + Forward * 150.0, Slot, ECC_Visibility));
			TestTrue(What + TEXT(": closed at its back"), Fixture.World->LineTraceSingleByChannel(Hit, Slot, Slot - Forward * 80.0, ECC_Visibility));
			const FVector Side = Transform.GetRotation().GetRightVector() * 110.0;
			TestTrue(What + TEXT(": a wall beside it"), Fixture.World->LineTraceSingleByChannel(Hit, Slot + Side + Forward * 150.0, Slot + Side, ECC_Visibility));
			// What sticks out behind the chamfer stays on this side of the hex walls' far faces.
			const double WallBack = 30.0;
			TArray<FVector> Behind = GetCorners(*Niche).FilterByPredicate([WallBack](const FVector& Corner) { return Corner.X < -WallBack; });
			TestFalse(What + TEXT(": the niche goes behind the wall"), Behind.IsEmpty());
			for (const FVector& Corner : Behind)
			{
				const FVector Back = Transform.GetLocation() + Transform.GetRotation().RotateVector(FVector(Corner.X, Corner.Y, 0.0));
				TestTrue(What + TEXT(": inside the cell"), GetFaceDistance(Back - Centre) < Geometry.TileSize / 2.0);
			}
			const double Width = FBox(Behind).GetSize().Y;
			NicheWidth = NicheWidth > 0.0 ? NicheWidth : Width;
			TestEqual(What + TEXT(": as wide as in any other chamfer"), Width, NicheWidth, 0.1);
			Niche->Destroy();
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuzzleSlotsChamferNichePlainTest, "TypicalShooter.PuzzleSlots.ChamferNichePlain", RunBuildTest::Flags)
bool FPuzzleSlotsChamferNichePlainTest::RunTest(const FString& Parameters)
{
	ShootingTest::FWorldFixture Fixture(true);
	const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	const FLevelChamfer Chamfer = LevelCorridorOutline::GetChamfers((1 << 0) | (1 << 3))[0];
	const FTransform Base = Geometry.GetChamferTransform(FLevelCell(0, 0, 0), Chamfer, 0);
	// A layer of a stack of two (a chamfer over a ramp) has no niche: its context says how tall the stack is (ChamferKinds R8).
	for (const int32 StackLayers : {2, 3})
	{
		const FString What = FString::Printf(TEXT("A stack of %d"), StackLayers);
		const FTransform Transform = Base;
		ALevelChamferNiche* Niche = Fixture.World->SpawnActor<ALevelChamferNiche>(ChamferTestContent::GetNiche(), Transform);
		if (!TestTrue(What + TEXT(": a niche while alone"), Niche && Niche->HasNiche()))
		{
			return false;
		}
		FLevelTilePrefabContext Context;
		Context.StackLayers = StackLayers;
		Niche->SetTileContext(Context);
		if (!TestTrue(What + TEXT(": a plain wall"), !Niche->HasNiche()))
		{
			return false;
		}
		// In the middle, where the niche would be open: the wall's front.
		const FVector Forward = Transform.GetRotation().GetForwardVector();
		const FVector Middle = Transform.GetLocation() + FVector(0.0, 0.0, 120.0);
		FHitResult Hit;
		TestTrue(What + TEXT(": closed in the middle"), Fixture.World->LineTraceSingleByChannel(Hit, Middle + Forward * 150.0, Middle, ECC_Visibility));
		Fixture.World->DestroyActor(Niche);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuzzleSlotsChamferNichesTest, "TypicalShooter.PuzzleSlots.ChamferNiches", RunBuildTest::Flags)
bool FPuzzleSlotsChamferNichesTest::RunTest(const FString& Parameters)
{
	using namespace PuzzleSlotsChamferNichesTest;
	ShootingTest::FWorldFixture Fixture(true);
	const ULevelBiome* Biome = RunBuildTest::MakeBiome();
	LevelBiomeTest::ReplaceTile(LevelBiomeTest::GetCorridorStyle(*Biome), ELevelTileRole::ChamferCorner, ChamferTestContent::GetNiche());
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
