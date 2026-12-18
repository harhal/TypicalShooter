// Tests for the cover the rooms builder puts on arenas (LevelStructures R3, R4): one actor per layout cover on the
// server, inside their cell (TileOccupancy R8): slabs through its middle corner to corner, corners from its middle, pillars
// up to the ceiling (two layers in a tall room); none on clients, gone on a rebuild.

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
		const FVector Centre = Geometry.GetCellLocation(Spot.Cell);
		TestTrue(Where + TEXT(": in the middle of its cell"), Cover->GetActorLocation().Equals(Centre, 1.f));
		TestEqual(Where + TEXT(": corner to corner"), Cover->Length, 2.f * Geometry.TileSize / UE_SQRT_3, 1.f);
		if (Spot.IsCorner())
		{
			// Towards the corner it opens on (TileOccupancy R7).
			const FVector Towards = (Geometry.GetCornerTransform(Spot.Cell, static_cast<int32>(Spot.Dir)).GetLocation() - Centre).GetSafeNormal2D();
			TestTrue(Where + TEXT(": open towards its corner"), (Cover->GetActorForwardVector() | Towards) > 0.99f);
			++Corners;
			continue;
		}
		// Along local Y from corner Dir to corner Dir + 3.
		const FVector Along = (Geometry.GetCornerTransform(Spot.Cell, static_cast<int32>(Spot.Dir)).GetLocation() - Centre).GetSafeNormal2D();
		TestTrue(Where + TEXT(": a slab from corner to corner"), FMath::Abs(Cover->GetActorRightVector() | Along) > 0.99f);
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
