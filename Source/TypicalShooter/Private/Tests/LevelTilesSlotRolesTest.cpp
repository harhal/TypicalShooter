// Decor / pillar / arena wall niche roles and trigger slot checks of tiles (PuzzleSlots R3, R4, R6, R12).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/LevelTheme.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileEnvelope.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "LevelGen/Tiles/LevelTriggerSlotComponent.h"

namespace LevelTilesSlotRolesTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	FLevelRoomGeometry MakeGeometry()
	{
		FLevelRoomGeometry Geometry;
		Geometry.TileSize = 800.f;
		Geometry.LayerHeight = 600.f;
		return Geometry;
	}

	ULevelTile* MakeTile(const ELevelTileRole Role)
	{
		ULevelTile* Tile = NewObject<ULevelTile>();
		Tile->Role = Role;
		Tile->Prefab = AActor::StaticClass();
		return Tile;
	}

	FLevelTileMeasure Measure(const FBox& Bounds, const TArray<FLevelTileTriggerSlot>& Slots)
	{
		FLevelTileMeasure Result;
		Result.Bounds = Bounds;
		Result.bBlocksPawn = true;
		Result.Slots = Slots;
		return Result;
	}

	bool HasIssue(const TArray<FLevelTileIssue>& Issues, const ELevelTileIssueSeverity Severity, const TCHAR* Part)
	{
		return Issues.ContainsByPredicate([Severity, Part](const FLevelTileIssue& Issue) { return Issue.Severity == Severity && Issue.Message.Contains(Part); });
	}

	/** A crate in front of the wall: the decor's origin, +X towards the wall. */
	const FBox GreyCrate(FVector(-60.0, -60.0, 0.0), FVector(60.0, 60.0, 120.0));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesEnvelopeDecorPillarTest, "TypicalShooter.LevelTiles.EnvelopeDecorPillar", LevelTilesSlotRolesTest::Flags)
bool FLevelTilesEnvelopeDecorPillarTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesSlotRolesTest;
	const FLevelRoomGeometry Geometry = MakeGeometry();
	const FBox Cover = LevelTileEnvelope::Get(ELevelTileRole::Cover, Geometry);
	TestTrue(TEXT("Cover role supports a wall-side crate"), Cover.IsInside(GreyCrate));

	const FBox GreyPillar(FVector(-80.0, -80.0, 0.0), FVector(80.0, 80.0, Geometry.LayerHeight * 2.0));
	const FBox Pillar = LevelTileEnvelope::Get(ELevelTileRole::Pillar, Geometry);
	TestTrue(TEXT("Pillar: a 160 cm pillar two layers high"), Pillar.IsInside(GreyPillar));
	TestFalse(TEXT("Pillar: not as wide as a cell"), Pillar.IsInside(GreyPillar.ExpandBy(FVector(Geometry.TileSize / 2.0, 0.0, 0.0))));

	const FBox GreyWall(FVector(-20.0, -Geometry.TileSize / UE_SQRT_3 / 2.0, 0.0), FVector(20.0, Geometry.TileSize / UE_SQRT_3 / 2.0, Geometry.LayerHeight));
	TestTrue(TEXT("Cover can hold face geometry, including chamfer niche variants"), Cover.IsInside(GreyWall));

	ULevelTheme* Theme = NewObject<ULevelTheme>();
	Theme->ThemeMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Engine/Wall.Wall")));
	TestTrue(TEXT("Cover keeps its own material"), LevelRoomStyles::GetMaterial(Theme, nullptr, ELevelTileRole::Cover).IsNull());
	TestTrue(TEXT("Pillar keeps its own materials"), LevelRoomStyles::GetMaterial(Theme, nullptr, ELevelTileRole::Pillar).IsNull());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesValidateSlotsTest, "TypicalShooter.LevelTiles.ValidateSlots", LevelTilesSlotRolesTest::Flags)
bool FLevelTilesValidateSlotsTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesSlotRolesTest;
	const FLevelRoomGeometry Geometry = MakeGeometry();
	const int32 Button = ULevelTriggerSlotComponent::MakeKinds({EArenaTriggerKind::Button});
	const FLevelTileTriggerSlot Front{FTransform(FRotator(0.0, 180.0, 0.0), FVector(-60.0, 0.0, 80.0)), Button};

	const FLevelTileMeasure Good = Measure(GreyCrate, {Front});
	const TArray<FLevelTileIssue> GoodIssues = LevelTileValidation::Check(*MakeTile(ELevelTileRole::Cover), &Good, Geometry);
	for (const FLevelTileIssue& Issue : GoodIssues)
	{
		AddInfo(Issue.Message);
	}
	TestTrue(TEXT("A decor crate with a slot on its front is fine"), GoodIssues.IsEmpty());

	const FLevelTileMeasure Far = Measure(GreyCrate, {{FTransform(FVector(-2000.0, 0.0, 80.0)), Button}});
	TestTrue(TEXT("A slot out of the role's space is an error"),
		HasIssue(LevelTileValidation::Check(*MakeTile(ELevelTileRole::Cover), &Far, Geometry), ELevelTileIssueSeverity::Error, TEXT("slot")));

	const FLevelTileMeasure Empty = Measure(GreyCrate, {{Front.Transform, ULevelTriggerSlotComponent::MakeKinds({EArenaTriggerKind::Mechanism})}});
	TestTrue(TEXT("A slot taking no trigger kind warns"),
		HasIssue(LevelTileValidation::Check(*MakeTile(ELevelTileRole::Cover), &Empty, Geometry), ELevelTileIssueSeverity::Warning, TEXT("slot")));

	const FBox GreyWall(FVector(-20.0, -200.0, 0.0), FVector(20.0, 200.0, Geometry.LayerHeight));
	const FLevelTileMeasure OnWall = Measure(GreyWall, {{FTransform(FVector(-20.0, 0.0, 100.0)), Button}});
	TestFalse(TEXT("Puzzle slots may appear on any tile role"),
		HasIssue(LevelTileValidation::Check(*MakeTile(ELevelTileRole::Wall), &OnWall, Geometry), ELevelTileIssueSeverity::Warning, TEXT("slot")));
	TestFalse(TEXT("... and on cover/chamfer variants"),
		HasIssue(LevelTileValidation::Check(*MakeTile(ELevelTileRole::Cover), &OnWall, Geometry), ELevelTileIssueSeverity::Warning, TEXT("slot")));
	TestFalse(TEXT("... and in a pillar"),
		HasIssue(LevelTileValidation::Check(*MakeTile(ELevelTileRole::Pillar), &OnWall, Geometry), ELevelTileIssueSeverity::Warning, TEXT("slot")));
	TestFalse(TEXT("... and in a room core (LevelGenerationRules B8)"),
		HasIssue(LevelTileValidation::Check(*MakeTile(ELevelTileRole::Core), &OnWall, Geometry), ELevelTileIssueSeverity::Warning, TEXT("slot")));
	return true;
}

#endif
