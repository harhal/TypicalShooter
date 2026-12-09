// Tests for the cover the rooms builder puts on arenas (LevelStructures R3, R4): one actor per layout cover on the
// server, slabs across their face, pillars at their corner up to the ceiling (two layers in a tall room), none on clients, gone on a rebuild.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
#include "Engine/StaticMeshActor.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelCover.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"

namespace LevelRoomsCoverBuiltTest
{
	ULevelBiome* MakeBiome()
	{
		ULevelBiome* Biome = NewObject<ULevelBiome>();
		const TSoftClassPtr<AActor> Piece(AStaticMeshActor::StaticClass());
		Biome->Rooms.Floor = Piece;
		Biome->Rooms.Ramp = Piece;
		Biome->Rooms.Wall = Piece;
		Biome->Rooms.Doorway = Piece;
		Biome->Rooms.Stripe = Piece;
		Biome->Rooms.DoorStripe = Piece;
		Biome->Rooms.Chamfer = Piece;
		return Biome;
	}

	ALevelRoomsBuilder* SpawnBuilder(UWorld& World, const ULevelBiome* Biome, const bool bGenerate)
	{
		ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Biome = Biome;
		Builder->Seed = 7;
		Builder->bGenerateOnBeginPlay = bGenerate;
		Builder->FinishSpawning(FTransform::Identity);
		return Builder;
	}

	/** Corner Dir of Cell: between faces Dir and Dir + 1. */
	FVector GetCorner(const FLevelRoomGeometry& Geometry, const FLevelCell& Cell, const ELevelCellDir Dir)
	{
		const float Circumradius = Geometry.TileSize / UE_SQRT_3;
		return Geometry.GetCellLocation(Cell) + FRotator(0.f, 60.f * static_cast<int32>(Dir) + 30.f, 0.f).Vector() * Circumradius;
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
	for (int32 Index = 0; Index < Layout.Covers.Num(); ++Index)
	{
		const FLevelCoverSpot& Spot = Layout.Covers[Index];
		const ALevelCover* Cover = Builder->GetCovers()[Index];
		const FString Where = FString::Printf(TEXT("Cover %s / %d"), *Spot.Cell.ToString(), int32(Spot.Dir));
		TestEqual(Where + TEXT(": its kind"), Cover->GetKind(), Spot.Kind);
		if (Spot.IsPillar())
		{
			const FVector Expected = Spot.bCentre ? Geometry.GetCellLocation(Spot.Cell) : GetCorner(Geometry, Spot.Cell, Spot.Dir);
			TestTrue(Where + TEXT(": a pillar at its corner or in the middle of its cell"), Cover->GetActorLocation().Equals(Expected, 1.f));
			const bool bTall = Layout.Blocks[Layout.GetBlockAt(Spot.Cell)].IsTall();
			TestEqual(Where + TEXT(": up to the ceiling (two layers in a tall room)"), Cover->PillarHeight, Geometry.LayerHeight * (bTall ? 2.f : 1.f));
			TestTrue(Where + TEXT(": wide enough to hide a character"), Cover->PillarSize >= 160.f);
			++Pillars;
			TallPillars += bTall ? 1 : 0;
			continue;
		}
		const FTransform Face = Geometry.GetFaceTransform(Spot.Cell, Spot.Dir);
		TestTrue(Where + TEXT(": a slab on its face"), Cover->GetActorLocation().Equals(Face.GetLocation(), 1.f));
		TestTrue(Where + TEXT(": across the face"), FMath::Abs(Cover->GetActorForwardVector() | Face.GetUnitAxis(EAxis::X)) > 0.99f);
		TestTrue(Where + TEXT(": leaves a way round on both ends"), Cover->Length < Geometry.TileSize / UE_SQRT_3 - 2.f * 100.f);
	}

	AddInfo(FString::Printf(TEXT("%d pillars, %d in tall rooms"), Pillars, TallPillars));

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
