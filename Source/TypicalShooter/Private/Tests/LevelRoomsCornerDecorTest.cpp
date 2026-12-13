// Decor in the corners of the cells (LevelGenerationRules B11): a CornerDecor tile at a cell corner between two of its walls
// that no wall decor took, FLevelRoomsParams::CornerDecorChance per such corner, pointing into the corner.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "RunBuildTestFixture.h"
#include "Engine/Note.h"
#include "Engine/TargetPoint.h"
#include "LevelGen/Rooms/LevelCorridorOutline.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileEnvelope.h"
#include "LevelGen/Tiles/LevelTileSet.h"

namespace LevelRoomsCornerDecorTest
{
	ALevelRoomsBuilder* Build(UWorld& World, const float Chance, const int32 WallDecor)
	{
		ULevelBiome* Biome = RunBuildTest::MakeBiome();
		ULevelTileSet* Set = NewObject<ULevelTileSet>(Biome);
		for (const TPair<ELevelTileRole, UClass*>& Entry : TArray<TPair<ELevelTileRole, UClass*>>{
			{ELevelTileRole::Decor, ATargetPoint::StaticClass()}, {ELevelTileRole::CornerDecor, ANote::StaticClass()}})
		{
			ULevelTile* Tile = NewObject<ULevelTile>(Set);
			Tile->Role = Entry.Key;
			Tile->Prefab = Entry.Value;
			Set->Tiles.Add(Tile);
		}
		Biome->Rooms.TileSet = Set;
		ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Biome = Biome;
		Builder->bGenerateOnBeginPlay = false;
		Builder->Rooms = LevelRoomsTest::MakeParams();
		Builder->Rooms.UnstyledDecorPerCell = {WallDecor, WallDecor};
		Builder->Rooms.CornerDecorChance = Chance;
		Builder->FinishSpawning(FTransform::Identity);
		Builder->GenerateAndBuild(3);
		return Builder;
	}

	TArray<const AActor*> GetOf(const ALevelRoomsBuilder& Builder, const UClass* Class)
	{
		TArray<const AActor*> Result;
		for (const AActor* Actor : Builder.GetPieces())
		{
			if (Actor && Actor->IsA(Class))
			{
				Result.Add(Actor);
			}
		}
		return Result;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsCornerDecorTest, "TypicalShooter.LevelRooms.CornerDecor", RunBuildTest::Flags)
bool FLevelRoomsCornerDecorTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsCornerDecorTest;
	ShootingTest::FWorldFixture Fixture(true);
	TestTrue(TEXT("Some corners get decor by default"), FLevelRoomsParams().CornerDecorChance > 0.f);

	// No wall decor, every corner between two walls: one corner decor each, pointing into its corner.
	ALevelRoomsBuilder* Builder = Build(*Fixture.World, 1.f, 0);
	const FLevelRoomLayout& Layout = Builder->GetLayout();
	const FLevelRoomGeometry& Geometry = Builder->GetGeometry();
	TMap<FLevelCell, TArray<int32>> WallFaces;
	for (const FLevelRoomPiece& Piece : LevelRoomPieces::Collect(Layout))
	{
		if (Piece.Kind == ELevelRoomPieceKind::Wall && !LevelCells::IsVertical(Piece.Dir))
		{
			WallFaces.FindOrAdd(Piece.Cell).Add(static_cast<int32>(LevelCells::ToFace(Piece.Dir)));
			WallFaces.FindOrAdd(LevelCells::GetNeighbor(Piece.Cell, Piece.Dir)).Add(static_cast<int32>(LevelCells::ToFace(LevelCells::Opposite(Piece.Dir))));
		}
	}
	const TArray<const AActor*> Corners = GetOf(*Builder, ANote::StaticClass());
	TestTrue(TEXT("Corner decor is placed"), Corners.Num() > 0);
	TSet<FVector> Seen;
	for (const AActor* Decor : Corners)
	{
		const FLevelCell Cell = Geometry.FindCell(Decor->GetActorLocation() + FVector(0.0, 0.0, 1.0));
		const FVector Out = Decor->GetActorLocation() - Geometry.GetCellLocation(Cell);
		const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(Out.Y, Out.X));
		// Corner F lies between faces F and F + 1 (a face's middle is halfway between corners F - 1 and F).
		int32 Corner = INDEX_NONE;
		for (int32 Index = 0; Index < 6; ++Index)
		{
			const FVector Point = FVector(LevelCorridorOutline::GetCorner(Index), 0.0);
			Corner = FVector::DotProduct(Point.GetSafeNormal(), Out.GetSafeNormal2D()) > 0.99 ? Index : Corner;
		}
		const TArray<int32> Faces = WallFaces.FindRef(Cell);
		TestTrue(TEXT("Between two walls of its cell"), Faces.Contains(Corner) && Faces.Contains((Corner + 1) % 6));
		TestTrue(TEXT("Pointing into the corner"), FMath::IsNearlyEqual(FRotator::NormalizeAxis(Decor->GetActorRotation().Yaw - Yaw), 0.0, 1.0));
		TestTrue(TEXT("Pulled in from the corner"), FMath::IsNearlyEqual(Out.Size2D(), Geometry.TileSize / UE_SQRT_3 * LevelTileEnvelope::DecorWallShare, 1.0));
		bool bAlready = false;
		Seen.Add(Decor->GetActorLocation(), &bAlready);
		TestFalse(TEXT("One per corner"), bAlready);
	}

	// Wall decor on every wall: no corner is left between two free walls.
	Builder->Destroy();
	Builder = Build(*Fixture.World, 1.f, 6);
	TestTrue(TEXT("Wall decor placed"), GetOf(*Builder, ATargetPoint::StaticClass()).Num() > 0);
	TestEqual(TEXT("Corners next to wall decor stay empty"), GetOf(*Builder, ANote::StaticClass()).Num(), 0);

	Builder->Destroy();
	Builder = Build(*Fixture.World, 0.f, 0);
	TestEqual(TEXT("Chance 0: none"), GetOf(*Builder, ANote::StaticClass()).Num(), 0);
	return true;
}

#endif
