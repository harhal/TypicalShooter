// Tests for the tile preview actor (LevelTiles R7).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
#include "ChamferTestContent.h"
#include "Components/LineBatchComponent.h"
#include "LevelGen/GreyBox/LevelGreyRewardPodium.h"
#include "TileTestContent.h"
#include "LevelGen/Rooms/LevelCorridorOutline.h"
#include "LevelGen/Rooms/LevelPieceSpawner.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTilePreview.h"
#include "LevelGen/Tiles/LevelTileSet.h"

namespace LevelTilesPreviewTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	ULevelTile* MakeTile(const ELevelTileRole Role, UClass* Prefab)
	{
		ULevelTile* Tile = NewObject<ULevelTile>();
		Tile->Role = Role;
		Tile->Prefab = Prefab;
		return Tile;
	}

	const TArray<FBatchedLine>& GetLines(const ALevelTilePreview& Preview)
	{
		return Preview.GetLines()->BatchedLines;
	}

	bool HasColor(const ALevelTilePreview& Preview, const FLinearColor& Color)
	{
		return GetLines(Preview).ContainsByPredicate([&Color](const FBatchedLine& Line) { return Line.Color.Equals(Color); });
	}

	/** A line from Start along Direction (any length). */
	bool HasRay(const ALevelTilePreview& Preview, const FVector& Start, const FVector& Direction)
	{
		return GetLines(Preview).ContainsByPredicate([&](const FBatchedLine& Line)
		{
			return Line.Start.Equals(Start, 1.0) && (Line.End - Line.Start).GetSafeNormal().Equals(Direction, 0.01);
		});
	}

	/** A vertical line standing on Point. */
	bool HasPost(const ALevelTilePreview& Preview, const FVector& Point)
	{
		return GetLines(Preview).ContainsByPredicate([&](const FBatchedLine& Line)
		{
			return Line.Start.Equals(Point, 1.0) && FMath::IsNearlyZero((Line.End - Line.Start).Size2D(), 1.0) && Line.End.Z > Line.Start.Z + 1.0;
		});
	}

	/** Lines of a hex outline around Center (both ends a circumradius away, on its floor). */
	int32 CountHexEdges(const ALevelTilePreview& Preview, const FVector& Center, const double Circumradius)
	{
		return GetLines(Preview).FilterByPredicate([&](const FBatchedLine& Line)
		{
			return FMath::IsNearlyEqual(FVector::Dist(Line.Start, Center), Circumradius, 1.0)
				&& FMath::IsNearlyEqual(FVector::Dist(Line.End, Center), Circumradius, 1.0);
		}).Num();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesTilePreviewTest, "TypicalShooter.LevelTiles.TilePreview", LevelTilesPreviewTest::Flags)
bool FLevelTilesTilePreviewTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesPreviewTest;
	ShootingTest::FWorldFixture Fixture;
	const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	const double Circumradius = Geometry.TileSize / UE_SQRT_3;
	const FTransform Origin(FRotator(0.0, 90.0, 0.0), FVector(1000.0, -500.0, 200.0));
	ALevelTilePreview* Preview = Fixture.World->SpawnActor<ALevelTilePreview>(ALevelTilePreview::StaticClass(), Origin);
	Preview->Tile = MakeTile(ELevelTileRole::Chamfer, ChamferTestContent::GetPlain());
	Preview->Rebuild();

	const AActor* Shown = Preview->GetPrefabActor();
	TestTrue(TEXT("The prefab is shown"), Shown && Shown->IsA(ChamferTestContent::GetPlain()));
	FLevelRoomPiece Chamfer;
	Chamfer.Kind = ELevelRoomPieceKind::Chamfer;
	Chamfer.Dir = ELevelCellDir::Right;
	Chamfer.Chamfer = LevelCorridorOutline::GetChamfers((1 << 0) | (1 << 3))[0];
	Chamfer.Layers = 1;
	const FTransform Expected = FLevelPieceSpawner::GetPieceTransform(Geometry, Chamfer) * Origin;
	TestTrue(TEXT("... where the builder puts a chamfer, relative to the preview"),
		Shown && Shown->GetActorTransform().Equals(Expected, 1.0));
	TestTrue(TEXT("A fitting tile has no issues"), Preview->Issues.IsEmpty());
	TestTrue(TEXT("... and a green envelope"), HasColor(*Preview, FLinearColor::Green));
	TestFalse(TEXT("... not a red one"), HasColor(*Preview, FLinearColor::Red));

	const FVector Center = Origin.GetLocation();
	TestTrue(TEXT("The cell's hex"), CountHexEdges(*Preview, Center, Circumradius) >= 6);
	const FVector Neighbor = Origin.TransformPosition(Geometry.GetCellLocation(LevelCells::GetNeighbor(FLevelCell(), ELevelCellDir::Left)));
	TestTrue(TEXT("Its neighbours' hexes"), CountHexEdges(*Preview, Neighbor, Circumradius) >= 6);
	const FVector FaceCorner = Origin.TransformPosition(FVector(LevelCorridorOutline::GetCorner(0) * Circumradius, 0.0));
	TestTrue(TEXT("The piece's face (posts at its corners)"), HasPost(*Preview, FaceCorner));
	TestTrue(TEXT("The origin's +X arrow"), HasRay(*Preview, Expected.GetLocation(), Expected.GetUnitAxis(EAxis::X)));
	const int32 LineCount = GetLines(*Preview).Num();
	const_cast<ULineBatchComponent*>(Preview->GetLines())->TickComponent(10.f, LEVELTICK_All, nullptr);
	TestEqual(TEXT("The lines stay while the world ticks (no lifetime)"), GetLines(*Preview).Num(), LineCount);
	TestTrue(TEXT("... drawn thick enough to see"), GetLines(*Preview).ContainsByPredicate([](const FBatchedLine& Line) { return Line.Thickness > 0.f; }));

	Preview->Tile = MakeTile(ELevelTileRole::Floor, ChamferTestContent::GetPlain());
	Preview->Rebuild();
	TestFalse(TEXT("A chamfer as a floor has issues"), Preview->Issues.IsEmpty());
	TestTrue(TEXT("... and a red envelope"), HasColor(*Preview, FLinearColor::Red));
	TestFalse(TEXT("... not a green one"), HasColor(*Preview, FLinearColor::Green));

	// Points come from the prefab's class, as the builder reads them (LevelGenerationRules B4).
	Preview->Tile = MakeTile(ELevelTileRole::RewardPoint, ALevelGreyRewardPodium::StaticClass());
	Preview->Rebuild();
	for (const FString& Issue : Preview->Issues)
	{
		AddInfo(Issue);
	}
	TestTrue(TEXT("A reward podium has its reward point"), Preview->Issues.IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesTilePreviewVariantsTest, "TypicalShooter.LevelTiles.TilePreviewVariants", LevelTilesPreviewTest::Flags)
bool FLevelTilesTilePreviewVariantsTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesPreviewTest;
	ShootingTest::FWorldFixture Fixture;
	ULevelTile* First = MakeTile(ELevelTileRole::Wall, TileTestContent::GetPrefab(ELevelTileRole::Floor));
	ULevelTile* Floor = MakeTile(ELevelTileRole::Floor, TileTestContent::GetPrefab(ELevelTileRole::Floor));
	ULevelTile* Second = MakeTile(ELevelTileRole::Wall, TileTestContent::GetPrefab(ELevelTileRole::Floor));
	ULevelTileSet* Set = NewObject<ULevelTileSet>();
	Set->AddTile(First);
	Set->AddTile(Floor);
	Set->AddTile(Second);
	Set->Roles.FindByPredicate([](const FLevelTileSetRole& Role) { return Role.Role == ELevelTileRole::Wall; })->Entries.AddDefaulted();
	ALevelTilePreview* Preview = Fixture.World->SpawnActor<ALevelTilePreview>();
	Preview->Set = Set;
	Preview->NextVariant();
	TestTrue(TEXT("Without a tile: the set's first"), Preview->Tile == First);
	Preview->NextVariant();
	TestTrue(TEXT("Next of the same role"), Preview->Tile == Second);
	Preview->NextVariant();
	TestTrue(TEXT("Wraps around"), Preview->Tile == First);
	TestTrue(TEXT("Shows it"), Preview->GetPrefabActor() != nullptr);
	return true;
}

#endif
