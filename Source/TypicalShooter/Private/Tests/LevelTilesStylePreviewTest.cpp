// Tests for the style preview on its mini layout (LevelTiles R8).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "EngineUtils.h"
#include "ShootingTestFixture.h"
#include "ChamferTestContent.h"
#include "TileTestContent.h"
#include "LevelTileTestPieces.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Tiles/LevelStylePreview.h"
#include "LevelGen/Tiles/LevelStylePreviewLayout.h"
#include "LevelGen/Tiles/LevelTileRole.h"
#include "LevelGen/Tiles/LevelTiles.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/LevelTheme.h"
#include "Materials/Material.h"

namespace LevelTilesStylePreviewTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** A grey class per role; walls are plain pieces (a grey edge has no default height). */
	ULevelTileSet* MakeSet()
	{
		ULevelTileSet* Set = NewObject<ULevelTileSet>();
		Set->AddTile(ELevelTileRole::Floor, TileTestContent::GetPrefab(ELevelTileRole::Floor));
		Set->AddTile(ELevelTileRole::Elevator, TileTestContent::GetPrefab(ELevelTileRole::Elevator));
		Set->AddTile(ELevelTileRole::Wall, ALevelTileTestPiece::StaticClass());
		Set->AddTile(ELevelTileRole::Door, TileTestContent::GetPrefab(ELevelTileRole::Door));
		Set->AddTile(ELevelTileRole::ChamferCorner, ChamferTestContent::GetPlain());
		return Set;
	}

	template <typename T>
	int32 Count(const TArray<TObjectPtr<AActor>>& Actors)
	{
		return Actors.FilterByPredicate([](const AActor* Actor) { return IsValid(Actor) && Actor->IsA<T>(); }).Num();
	}

	int32 CountInWorld(UWorld& World)
	{
		int32 Found = 0;
		for (TActorIterator<AActor> It(&World); It; ++It)
		{
			Found += IsValid(*It) && It->IsA<ALevelTileActor>() ? 1 : 0;
		}
		return Found;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesStylePreviewLayoutTest, "TypicalShooter.LevelTiles.StylePreviewLayout", LevelTilesStylePreviewTest::Flags)
bool FLevelTilesStylePreviewLayoutTest::RunTest(const FString& Parameters)
{
	const FLevelRoomLayout Layout = LevelStylePreviewLayout::Make();
	const TArray<FLevelRoomPiece> Pieces = LevelRoomPieces::Collect(Layout);
	for (const ELevelTileRole Role : {ELevelTileRole::Floor, ELevelTileRole::Elevator, ELevelTileRole::Wall, ELevelTileRole::Door,
		ELevelTileRole::ChamferCorner, ELevelTileRole::Floor})
	{
		TestTrue(FString::Printf(TEXT("The mini layout has a %s"), *StaticEnum<ELevelTileRole>()->GetNameStringByValue(static_cast<int64>(Role))),
			Pieces.ContainsByPredicate([Role](const FLevelRoomPiece& Piece) { return LevelTiles::GetRole(Piece) == Role; }));
	}
	for (const ELevelRoomKind Kind : {ELevelRoomKind::SmallArena, ELevelRoomKind::Corridor, ELevelRoomKind::BigArena})
	{
		TestTrue(TEXT("Corridors and arenas"), Layout.Blocks.ContainsByPredicate([Kind](const FLevelBlock& Block) { return Block.Kind == Kind; }));
	}
	TestTrue(TEXT("A tall arena"), Layout.Blocks.ContainsByPredicate([](const FLevelBlock& Block) { return Block.IsTall(); }));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesStylePreviewTest, "TypicalShooter.LevelTiles.StylePreview", LevelTilesStylePreviewTest::Flags)
bool FLevelTilesStylePreviewTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesStylePreviewTest;
	ShootingTest::FWorldFixture Fixture;
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	Fixture.World->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([Cube](AActor* Actor)
	{
		if (const ALevelTileTestPiece* Piece = Cast<ALevelTileTestPiece>(Actor))
		{
			Piece->Mesh->SetMobility(EComponentMobility::Movable);
			Piece->Mesh->SetStaticMesh(Cube);
		}
	}));
	const FTransform Origin(FRotator(0.0, 30.0, 0.0), FVector(-2000.0, 500.0, 100.0));
	ALevelStylePreview* Preview = Fixture.World->SpawnActor<ALevelStylePreview>(ALevelStylePreview::StaticClass(), Origin);
	Preview->TileSet = MakeSet();
	ULevelTheme* Theme = NewObject<ULevelTheme>();
	UMaterial* Master = NewObject<UMaterial>();
	Theme->ThemeMaterial = Master;
	Preview->Theme = Theme;
	Preview->Rebuild();

	const TArray<TObjectPtr<AActor>>& Shown = Preview->GetPieces();
	TestTrue(TEXT("Floors"), Shown.ContainsByPredicate([](const AActor* Actor) { return Actor && Actor->IsA(TileTestContent::GetPrefab(ELevelTileRole::Floor)); }));
	TestTrue(TEXT("A ramp"), Shown.ContainsByPredicate([](const AActor* Actor) { return Actor && Actor->IsA(TileTestContent::GetPrefab(ELevelTileRole::Elevator)); }));
	TestTrue(TEXT("Walls"), Count<ALevelTileTestPiece>(Shown) > 0);
	TestTrue(TEXT("Doors"), Count<ALevelDoor>(Shown) > 0);
	TestTrue(TEXT("Chamfers"), Shown.ContainsByPredicate([](const AActor* Actor) { return Actor && Actor->IsA(ChamferTestContent::GetPlain()); }));
	TestTrue(TEXT("A grate: a floor tile in the Grate variant"), Shown.ContainsByPredicate([](const AActor* Actor)
	{
		const ALevelTileActor* Tile = Cast<ALevelTileActor>(Actor);
		return Tile && Tile->IsA(TileTestContent::GetPrefab(ELevelTileRole::Floor)) && Tile->GetTileContext().Variant == ELevelTileVariant::Grate;
	}));
	TestTrue(TEXT("Pieces are not saved with the map"), Shown.Num() > 0 && Shown[0]->HasAnyFlags(RF_Transient));

	const bool bAtOrigin = Shown.ContainsByPredicate([&Origin](const AActor* Actor)
	{
		return Actor->IsA(TileTestContent::GetPrefab(ELevelTileRole::Floor)) && Actor->GetActorLocation().Equals(Origin.GetLocation(), 1.0);
	});
	TestTrue(TEXT("The layout stands on the preview (cell 0 at its origin)"), bAtOrigin);

	auto Wears = [](const AActor* Actor, const UMaterial* Material)
	{
		const UStaticMeshComponent* Mesh = Actor->FindComponentByClass<UStaticMeshComponent>();
		return Mesh && Mesh->GetMaterial(0) && Mesh->GetMaterial(0)->GetMaterial() == Material;
	};
	const int32 Edges = Count<ALevelTileTestPiece>(Shown);
	const int32 Themed = Shown.FilterByPredicate([&](const AActor* Actor) { return Actor->IsA<ALevelTileTestPiece>() && Wears(Actor, Master); }).Num();
	TestTrue(TEXT("Walls wear the theme's master material"), Edges > 0 && Themed == Edges);

	const int32 Before = CountInWorld(*Fixture.World);
	Preview->Rebuild();
	TestEqual(TEXT("Rebuilding replaces the pieces"), CountInWorld(*Fixture.World), Before);
	Preview->Destroy();
	TestEqual(TEXT("The pieces go with the preview"), CountInWorld(*Fixture.World), 0);
	return true;
}

#endif
