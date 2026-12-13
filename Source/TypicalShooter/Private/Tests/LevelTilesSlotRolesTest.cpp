// Decor / pillar / arena wall niche roles and trigger slot checks of tiles (PuzzleSlots R3, R4, R6, R12).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/LevelVisualTheme.h"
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
	const FBox Decor = LevelTileEnvelope::Get(ELevelTileRole::Decor, Geometry);
	TestTrue(TEXT("Decor holds a crate at its origin"), Decor.IsInside(GreyCrate));
	TestTrue(TEXT("... up to the wall (+X)"), Decor.IsInside(GreyCrate.ShiftBy(FVector(50.0, 0.0, 0.0))));
	TestFalse(TEXT("... not through the wall"), Decor.IsInside(GreyCrate.ShiftBy(FVector(Geometry.TileSize * 0.3, 0.0, 0.0))));
	TestFalse(TEXT("... not in the middle of the cell"), Decor.IsInside(GreyCrate.ShiftBy(FVector(-Geometry.TileSize * 0.4, 0.0, 0.0))));
	TestFalse(TEXT("... not above a layer"), Decor.IsInside(GreyCrate.ShiftBy(FVector(0.0, 0.0, Geometry.LayerHeight))));

	const FBox GreyPillar(FVector(-80.0, -80.0, 0.0), FVector(80.0, 80.0, Geometry.LayerHeight * 2.0));
	const FBox Pillar = LevelTileEnvelope::Get(ELevelTileRole::Pillar, Geometry);
	TestTrue(TEXT("Pillar: a 160 cm pillar two layers high"), Pillar.IsInside(GreyPillar));
	TestFalse(TEXT("Pillar: not as wide as a cell"), Pillar.IsInside(GreyPillar.ExpandBy(FVector(Geometry.TileSize / 2.0, 0.0, 0.0))));

	const FBox GreyWall(FVector(-20.0, -Geometry.TileSize / UE_SQRT_3 / 2.0, 0.0), FVector(20.0, Geometry.TileSize / UE_SQRT_3 / 2.0, Geometry.LayerHeight));
	TestTrue(TEXT("Wall niche: the wall's space"), LevelTileEnvelope::Get(ELevelTileRole::WallNiche, Geometry).Equals(LevelTileEnvelope::Get(ELevelTileRole::Wall, Geometry)));
	TestTrue(TEXT("... holds a grey wall"), LevelTileEnvelope::Get(ELevelTileRole::WallNiche, Geometry).IsInside(GreyWall));

	FLevelVisualTheme Theme;
	Theme.WallMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Engine/Wall.Wall")));
	Theme.NicheMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Engine/Niche.Niche")));
	TestEqual(TEXT("Wall niche: the wall's material"), Theme.GetMaterial(ELevelTileRole::WallNiche), Theme.WallMaterial);
	TestTrue(TEXT("Decor keeps its own materials"), Theme.GetMaterial(ELevelTileRole::Decor).IsNull());
	TestTrue(TEXT("Pillar keeps its own materials"), Theme.GetMaterial(ELevelTileRole::Pillar).IsNull());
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
	const TArray<FLevelTileIssue> GoodIssues = LevelTileValidation::Check(*MakeTile(ELevelTileRole::Decor), &Good, Geometry);
	for (const FLevelTileIssue& Issue : GoodIssues)
	{
		AddInfo(Issue.Message);
	}
	TestTrue(TEXT("A decor crate with a slot on its front is fine"), GoodIssues.IsEmpty());

	const FLevelTileMeasure Far = Measure(GreyCrate, {{FTransform(FVector(-2000.0, 0.0, 80.0)), Button}});
	TestTrue(TEXT("A slot out of the role's space is an error"),
		HasIssue(LevelTileValidation::Check(*MakeTile(ELevelTileRole::Decor), &Far, Geometry), ELevelTileIssueSeverity::Error, TEXT("slot")));

	const FLevelTileMeasure Empty = Measure(GreyCrate, {{Front.Transform, ULevelTriggerSlotComponent::MakeKinds({EArenaTriggerKind::Mechanism})}});
	TestTrue(TEXT("A slot taking no trigger kind warns"),
		HasIssue(LevelTileValidation::Check(*MakeTile(ELevelTileRole::Decor), &Empty, Geometry), ELevelTileIssueSeverity::Warning, TEXT("slot")));

	const FBox GreyWall(FVector(-20.0, -200.0, 0.0), FVector(20.0, 200.0, Geometry.LayerHeight));
	const FLevelTileMeasure OnWall = Measure(GreyWall, {{FTransform(FVector(-20.0, 0.0, 100.0)), Button}});
	TestTrue(TEXT("Slots in a role that does not carry them warn"),
		HasIssue(LevelTileValidation::Check(*MakeTile(ELevelTileRole::Wall), &OnWall, Geometry), ELevelTileIssueSeverity::Warning, TEXT("slot")));
	TestFalse(TEXT("... but are fine in a wall niche"),
		HasIssue(LevelTileValidation::Check(*MakeTile(ELevelTileRole::WallNiche), &OnWall, Geometry), ELevelTileIssueSeverity::Warning, TEXT("slot")));
	TestFalse(TEXT("... and in a pillar"),
		HasIssue(LevelTileValidation::Check(*MakeTile(ELevelTileRole::Pillar), &OnWall, Geometry), ELevelTileIssueSeverity::Warning, TEXT("slot")));
	TestFalse(TEXT("... and in a room core (LevelGenerationRules B8)"),
		HasIssue(LevelTileValidation::Check(*MakeTile(ELevelTileRole::Core), &OnWall, Geometry), ELevelTileIssueSeverity::Warning, TEXT("slot")));
	return true;
}

#endif
