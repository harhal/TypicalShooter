// Tests for the cover the rooms builder puts on arenas (LevelStructures R3, R4): one actor per layout cover on the
// server, slabs across their face, pillars at their corner up to the ceiling (two layers in a tall room), none on clients, gone on a rebuild.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelBiomeTestFixture.h"
#include "ShootingTestFixture.h"
#include "Engine/StaticMeshActor.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelCover.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"

namespace LevelRoomsCoverBuiltTest
{
	ULevelBiome* MakeBiome()
	{
		ULevelBiome* Biome = LevelBiomeTest::MakeBiome();
		return Biome;
	}

	ALevelRoomsBuilder* SpawnBuilder(UWorld& World, const ULevelBiome* Biome, const bool bGenerate)
	{
		ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Biome = Biome;
		Builder->Seed = 7;
		Builder->bGenerateOnBeginPlay = bGenerate;
		// Corners often enough to see the builder place them (TileOccupancy R7).
		Builder->Rooms.Cover.CornerWeight = 3.f;
		Builder->FinishSpawning(FTransform::Identity);
		return Builder;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsCoverBuiltTest, "TypicalShooter.LevelRooms.Cover.Built",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelRoomsCoverBuiltTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsCoverBuiltTest;
	ShootingTest::FWorldFixture Fixture(true);
	ALevelRoomsBuilder* Builder = SpawnBuilder(*Fixture.World, MakeBiome(), true);
	const FLevelRoomLayout& Layout = Builder->GetLayout();
	const FLevelRoomGeometry& Geometry = Builder->GetGeometry();
	if (!TestTrue(TEXT("The level has cover"), Layout.Covers.Num() > 0)
		|| !TestEqual(TEXT("A cover actor per layout cover"), Builder->GetCovers().Num(), Layout.Covers.Num()))
	{
		return false;
	}
	int32 Pillars = 0;
	int32 TallPillars = 0;
	int32 Moved = 0;
	int32 Corners = 0;
	for (int32 Index = 0; Index < Layout.Covers.Num(); ++Index)
	{
		const FLevelCoverSpot& Spot = Layout.Covers[Index];
		const ALevelCover* Cover = Builder->GetCovers()[Index];
		const FString Where = FString::Printf(TEXT("Cover %s / %d"), *Spot.Cell.ToString(), int32(Spot.Dir));
		TestEqual(Where + TEXT(": its kind"), Cover->GetKind(), Spot.Kind);
		if (Spot.IsPillar())
		{
			// From the middle of its cell, drawn to the cover beside it (TileOccupancy R3b), but within the cell.
			const FVector Centre = Geometry.GetCellLocation(Spot.Cell);
			TestEqual(Where + TEXT(": on its floor"), Cover->GetActorLocation().Z, Centre.Z, 1.0);
			TestTrue(Where + TEXT(": a pillar within its cell"),
				FVector::Dist2D(Cover->GetActorLocation(), Centre) <= Geometry.TileSize * 0.5f - Cover->PillarSize * 0.5f + 1.f);
			Moved += FVector::Dist2D(Cover->GetActorLocation(), Centre) > 1.f ? 1 : 0;
			const bool bTall = Layout.Blocks[Layout.GetBlockAt(Spot.Cell)].IsTall();
			TestEqual(Where + TEXT(": up to the ceiling (two layers in a tall room)"), Cover->PillarHeight, Geometry.LayerHeight * (bTall ? 2.f : 1.f));
			TestTrue(Where + TEXT(": still wider than a character"), Cover->PillarSize >= 100.f);
			++Pillars;
			TallPillars += bTall ? 1 : 0;
			continue;
		}
		if (Spot.IsCorner())
		{
			// At its cell's corner, pointing out through it (TileOccupancy R7).
			const FTransform Corner = Geometry.GetCornerTransform(Spot.Cell, static_cast<int32>(Spot.Dir));
			TestTrue(Where + TEXT(": a corner at its cell's corner"), Cover->GetActorLocation().Equals(Corner.GetLocation(), 1.f));
			TestTrue(Where + TEXT(": out through it"), (Cover->GetActorForwardVector() | Corner.GetUnitAxis(EAxis::X)) > 0.99f);
			TestTrue(Where + TEXT(": its walls leave a way along both faces"), Cover->Length < Geometry.TileSize / UE_SQRT_3 - 100.f);
			++Corners;
			continue;
		}
		const FTransform Face = Geometry.GetFaceTransform(Spot.Cell, Spot.Dir);
		TestTrue(Where + TEXT(": a slab on its face"), Cover->GetActorLocation().Equals(Face.GetLocation(), 1.f));
		TestTrue(Where + TEXT(": across the face"), FMath::Abs(Cover->GetActorForwardVector() | Face.GetUnitAxis(EAxis::X)) > 0.99f);
		TestTrue(Where + TEXT(": leaves a way round on both ends"), Cover->Length < Geometry.TileSize / UE_SQRT_3 - 2.f * 100.f);
	}

	AddInfo(FString::Printf(TEXT("%d pillars, %d in tall rooms, %d drawn to cover beside; %d corners"), Pillars, TallPillars, Moved, Corners));

	TestTrue(TEXT("Corners were built"), Corners > 0);

	ALevelRoomsBuilder* Client = SpawnBuilder(*Fixture.World, nullptr, false);
	Client->ApplyBuildInfo(Builder->GetBuildInfo());
	TestTrue(TEXT("Clients spawn no cover (it is replicated)"), Client->GetCovers().IsEmpty());
	Client->Destroy();

	TWeakObjectPtr<ALevelCover> Old = Builder->GetCovers()[0];
	Builder->GenerateAndBuild(Layout.Seed + 1);
	TestFalse(TEXT("A rebuild removes the old cover"), Old.IsValid());
	return true;
}

#endif
