// Tests for the style preview on its mini layout (LevelTiles R8).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "EngineUtils.h"
#include "ShootingTestFixture.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "LevelGen/GreyBox/LevelGreyChamfer.h"
#include "LevelGen/GreyBox/LevelGreyRamp.h"
#include "LevelGen/GreyBox/LevelGreyStripe.h"
#include "LevelGen/GreyBox/LevelGreyTile.h"
#include "LevelGen/Rooms/LevelGrate.h"
#include "LevelGen/Rooms/LevelRailing.h"
#include "LevelGen/Tiles/LevelStylePreview.h"
#include "LevelGen/Tiles/LevelStylePreviewLayout.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTiles.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTileStyle.h"
#include "Materials/Material.h"

namespace LevelTilesStylePreviewTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	void Add(ULevelTileSet& Set, const ELevelTileRole Role, UClass* Prefab)
	{
		ULevelTile* Tile = NewObject<ULevelTile>();
		Tile->Role = Role;
		Tile->Prefab = Prefab;
		Set.Tiles.Add(Tile);
	}

	/** A grey class per role; walls and doorways are plain mesh actors (a grey edge has no default height). */
	ULevelTileSet* MakeSet()
	{
		ULevelTileSet* Set = NewObject<ULevelTileSet>();
		Add(*Set, ELevelTileRole::Floor, ALevelGreyTile::StaticClass());
		Add(*Set, ELevelTileRole::Ramp, ALevelGreyRamp::StaticClass());
		Add(*Set, ELevelTileRole::Wall, AStaticMeshActor::StaticClass());
		Add(*Set, ELevelTileRole::Doorway, AStaticMeshActor::StaticClass());
		Add(*Set, ELevelTileRole::Stripe, ALevelGreyStripe::StaticClass());
		Add(*Set, ELevelTileRole::DoorStripe, ALevelGreyStripe::StaticClass());
		Add(*Set, ELevelTileRole::Chamfer, ALevelGreyChamfer::StaticClass());
		Add(*Set, ELevelTileRole::Railing, ALevelRailing::StaticClass());
		Add(*Set, ELevelTileRole::Grate, ALevelGrate::StaticClass());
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
			Found += IsValid(*It) && (It->IsA<ALevelGreyBox>() || It->IsA<AStaticMeshActor>() || It->IsA<ALevelRailing>() || It->IsA<ALevelGrate>()) ? 1 : 0;
		}
		return Found;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesStylePreviewLayoutTest, "TypicalShooter.LevelTiles.StylePreviewLayout", LevelTilesStylePreviewTest::Flags)
bool FLevelTilesStylePreviewLayoutTest::RunTest(const FString& Parameters)
{
	const FLevelRoomLayout Layout = LevelStylePreviewLayout::Make();
	const TArray<FLevelRoomPiece> Pieces = LevelRoomPieces::Collect(Layout);
	for (const ELevelTileRole Role : {ELevelTileRole::Floor, ELevelTileRole::Ramp, ELevelTileRole::Wall, ELevelTileRole::Doorway,
		ELevelTileRole::Stripe, ELevelTileRole::DoorStripe, ELevelTileRole::Chamfer, ELevelTileRole::Railing, ELevelTileRole::Grate})
	{
		TestTrue(FString::Printf(TEXT("The mini layout has a %s"), *StaticEnum<ELevelTileRole>()->GetNameStringByValue(static_cast<int64>(Role))),
			Pieces.ContainsByPredicate([Role](const FLevelRoomPiece& Piece) { return LevelTiles::GetRole(Piece) == Role; }));
	}
	for (const ELevelRoomKind Kind : {ELevelRoomKind::Normal, ELevelRoomKind::Corridor, ELevelRoomKind::BigArena})
	{
		TestTrue(TEXT("Room, corridors and an arena"), Layout.Blocks.ContainsByPredicate([Kind](const FLevelBlock& Block) { return Block.Kind == Kind; }));
	}
	TestTrue(TEXT("A tall room"), Layout.Blocks.ContainsByPredicate([](const FLevelBlock& Block) { return Block.IsTall(); }));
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
		if (const AStaticMeshActor* Mesh = Cast<AStaticMeshActor>(Actor))
		{
			Mesh->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Mesh->GetStaticMeshComponent()->SetStaticMesh(Cube);
		}
	}));
	const FTransform Origin(FRotator(0.0, 30.0, 0.0), FVector(-2000.0, 500.0, 100.0));
	ALevelStylePreview* Preview = Fixture.World->SpawnActor<ALevelStylePreview>(ALevelStylePreview::StaticClass(), Origin);
	Preview->TileSet = MakeSet();
	ULevelTileStyle* Style = NewObject<ULevelTileStyle>();
	UMaterial* WallMaterial = NewObject<UMaterial>();
	UMaterial* DoorwayMaterial = NewObject<UMaterial>();
	Style->Theme.WallMaterial = WallMaterial;
	Style->Theme.DoorwayMaterial = DoorwayMaterial;
	Preview->Style = Style;
	Preview->Rebuild();

	const TArray<TObjectPtr<AActor>>& Shown = Preview->GetPieces();
	TestTrue(TEXT("Floors"), Count<ALevelGreyTile>(Shown) > 0);
	TestTrue(TEXT("A ramp"), Count<ALevelGreyRamp>(Shown) > 0);
	TestTrue(TEXT("Walls and doorways"), Count<AStaticMeshActor>(Shown) > 0);
	TestTrue(TEXT("Stripes"), Count<ALevelGreyStripe>(Shown) > 0);
	TestTrue(TEXT("Chamfers"), Count<ALevelGreyChamfer>(Shown) > 0);
	TestTrue(TEXT("A railing"), Count<ALevelRailing>(Shown) > 0);
	TestTrue(TEXT("A grate"), Count<ALevelGrate>(Shown) > 0);
	TestTrue(TEXT("Pieces are not saved with the map"), Shown.Num() > 0 && Shown[0]->HasAnyFlags(RF_Transient));

	const bool bAtOrigin = Shown.ContainsByPredicate([&Origin](const AActor* Actor)
	{
		return Actor->IsA<ALevelGreyTile>() && Actor->GetActorLocation().Equals(Origin.GetLocation(), 1.0);
	});
	TestTrue(TEXT("The layout stands on the preview (cell 0 at its origin)"), bAtOrigin);

	auto Wears = [](const AActor* Actor, const UMaterial* Material)
	{
		const UStaticMeshComponent* Mesh = Actor->FindComponentByClass<UStaticMeshComponent>();
		return Mesh && Mesh->GetMaterial(0) && Mesh->GetMaterial(0)->GetMaterial() == Material;
	};
	const int32 Edges = Count<AStaticMeshActor>(Shown);
	const int32 Walls = Shown.FilterByPredicate([&](const AActor* Actor) { return Actor->IsA<AStaticMeshActor>() && Wears(Actor, WallMaterial); }).Num();
	const int32 Doorways = Shown.FilterByPredicate([&](const AActor* Actor) { return Actor->IsA<AStaticMeshActor>() && Wears(Actor, DoorwayMaterial); }).Num();
	TestTrue(TEXT("Walls wear the style's wall material, doorways its doorway material"), Walls > 0 && Doorways > 0 && Walls + Doorways == Edges);

	const int32 Before = CountInWorld(*Fixture.World);
	Preview->Rebuild();
	TestEqual(TEXT("Rebuilding replaces the pieces"), CountInWorld(*Fixture.World), Before);
	Preview->Destroy();
	TestEqual(TEXT("The pieces go with the preview"), CountInWorld(*Fixture.World), 0);
	return true;
}

#endif
