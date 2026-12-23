// Tiles adapt to the variant in their context (BiomeSettings T2b): the parts of the variant's group replace those of the default
// one in a wall over an overlook, a floor between two blocks is a grate.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
#include "TileTestContent.h"
#include "Components/StaticMeshComponent.h"
#include "LevelGen/Tiles/LevelTileVariantComponent.h"

namespace LevelTilesPrefabVariantsTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	void SetVariant(ALevelTilePrefabActor& Actor, const ELevelTileVariant Variant)
	{
		FLevelTilePrefabContext Context;
		Context.Variant = Variant;
		Actor.SetTileContext(Context);
	}

	/** What collides (the tile bounds preview does not). */
	FBox GetBounds(const AActor& Actor)
	{
		return Actor.GetComponentsBoundingBox(false);
	}

	/** Meshes of Variant's group that are seen. */
	int32 CountShown(const AActor& Actor, const ELevelTileVariant Variant)
	{
		TInlineComponentArray<UStaticMeshComponent*> Meshes(&Actor);
		return Meshes.FilterByPredicate([Variant](const UStaticMeshComponent* Mesh)
		{
			const ULevelTileVariantComponent* Group = Cast<ULevelTileVariantComponent>(Mesh->GetAttachParent());
			return Mesh->GetVisibleFlag() && Group && Group->Variant == Variant;
		}).Num();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesPrefabVariantsTest, "TypicalShooter.LevelTiles.PrefabVariants", LevelTilesPrefabVariantsTest::Flags)
bool FLevelTilesPrefabVariantsTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesPrefabVariantsTest;
	ShootingTest::FWorldFixture Fixture;
	ALevelTilePrefabActor* Wall = Fixture.World->SpawnActor<ALevelTilePrefabActor>(TileTestContent::GetPrefab(ELevelTileRole::Wall), FTransform::Identity);
	if (!TestNotNull(TEXT("The grey wall"), Wall))
	{
		return false;
	}
	TestTrue(TEXT("A plain wall is full height"), GetBounds(*Wall).Max.Z > 550.0);
	const int32 Parts = CountShown(*Wall, ELevelTileVariant::Default);
	TestTrue(TEXT("... of its default parts"), Parts > 0 && CountShown(*Wall, ELevelTileVariant::Overlook) == 0);

	SetVariant(*Wall, ELevelTileVariant::Overlook);
	const FBox Railing = GetBounds(*Wall);
	TestTrue(TEXT("Over an overlook it is a low railing"), Railing.Max.Z > 50.0 && Railing.Max.Z < 150.0);
	TestTrue(TEXT("... of its overlook parts alone"), CountShown(*Wall, ELevelTileVariant::Overlook) > 0 && CountShown(*Wall, ELevelTileVariant::Default) == 0);
	FHitResult Hit;
	TestFalse(TEXT("... with a gap in the middle"), Fixture.World->LineTraceSingleByChannel(Hit, FVector(-100.0, 0.0, 50.0), FVector(100.0, 0.0, 50.0), ECC_Visibility));
	SetVariant(*Wall, ELevelTileVariant::Default);
	TestTrue(TEXT("Back to the default: the wall again"), GetBounds(*Wall).Max.Z > 550.0 && CountShown(*Wall, ELevelTileVariant::Default) == Parts);

	SetVariant(*Wall, ELevelTileVariant::Grate);
	TestEqual(TEXT("A variant the tile has no parts for: the default ones"), CountShown(*Wall, ELevelTileVariant::Default), Parts);

	ALevelTilePrefabActor* Floor = Fixture.World->SpawnActor<ALevelTilePrefabActor>(TileTestContent::GetPrefab(ELevelTileRole::Floor), FTransform::Identity);
	if (!TestNotNull(TEXT("The grey floor"), Floor))
	{
		return false;
	}
	const FVector Above(60.0, 40.0, 200.0);
	const FVector Below(60.0, 40.0, -200.0);
	TestTrue(TEXT("A plain floor blocks sight"), Fixture.World->LineTraceSingleByChannel(Hit, Above, Below, ECC_Visibility));
	SetVariant(*Floor, ELevelTileVariant::Grate);
	TestFalse(TEXT("A grate lets sight pass"), Fixture.World->LineTraceSingleByChannel(Hit, Above, Below, ECC_Visibility));
	TestTrue(TEXT("... and is thin"), GetBounds(*Floor).Min.Z > -50.0);
	return true;
}

#endif
