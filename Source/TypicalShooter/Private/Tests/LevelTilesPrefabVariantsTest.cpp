// The grey wall / floor adapt to the variant in their tile context (BiomeSettings T2b): a wall over an overlook becomes a
// low railing, a floor between two blocks a grate; art kit parts dress the plain piece only.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "LevelGen/GreyBox/LevelGreyEdge.h"
#include "LevelGen/GreyBox/LevelGreyTile.h"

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

	int32 CountMeshes(const AActor& Actor, const TCHAR* MeshName)
	{
		TInlineComponentArray<UStaticMeshComponent*> Meshes(&Actor);
		return Meshes.FilterByPredicate([MeshName](const UStaticMeshComponent* Mesh)
		{
			return Mesh->GetStaticMesh() && Mesh->GetStaticMesh()->GetName() == MeshName;
		}).Num();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesPrefabVariantsTest, "TypicalShooter.LevelTiles.PrefabVariants", LevelTilesPrefabVariantsTest::Flags)
bool FLevelTilesPrefabVariantsTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesPrefabVariantsTest;
	ShootingTest::FWorldFixture Fixture;
	FActorSpawnParameters Deferred;
	Deferred.bDeferConstruction = true;
	ALevelGreyEdge* Wall = Fixture.World->SpawnActor<ALevelGreyEdge>(ALevelGreyEdge::StaticClass(), FTransform::Identity, Deferred);
	Wall->WallHeight = 600.f;
	FLevelKitPart Part;
	Part.Mesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Engine/BasicShapes/Sphere.Sphere")));
	Wall->KitParts.Add(Part);
	Wall->FinishSpawning(FTransform::Identity);
	TestTrue(TEXT("A plain wall is full height"), GetBounds(*Wall).Max.Z > 550.0);
	TestEqual(TEXT("... dressed with its kit part"), CountMeshes(*Wall, TEXT("Sphere")), 1);

	SetVariant(*Wall, ELevelTileVariant::Overlook);
	const FBox Railing = GetBounds(*Wall);
	TestTrue(TEXT("Over an overlook it is a low railing"), Railing.Max.Z > 50.0 && Railing.Max.Z < 150.0);
	TestEqual(TEXT("... of two bars"), CountMeshes(*Wall, TEXT("Cube")), 2);
	TestEqual(TEXT("... without the kit parts"), CountMeshes(*Wall, TEXT("Sphere")), 0);
	FHitResult Hit;
	TestFalse(TEXT("... with a gap in the middle"), Fixture.World->LineTraceSingleByChannel(Hit, FVector(-100.0, 0.0, 50.0), FVector(100.0, 0.0, 50.0), ECC_Visibility));
	SetVariant(*Wall, ELevelTileVariant::Default);
	TestTrue(TEXT("Back to the default: the wall again"), GetBounds(*Wall).Max.Z > 550.0 && CountMeshes(*Wall, TEXT("Sphere")) == 1);

	ALevelGreyTile* Floor = Fixture.World->SpawnActor<ALevelGreyTile>(ALevelGreyTile::StaticClass(), FTransform::Identity);
	const FVector Above(60.0, 40.0, 200.0);
	const FVector Below(60.0, 40.0, -200.0);
	TestTrue(TEXT("A plain floor blocks sight"), Fixture.World->LineTraceSingleByChannel(Hit, Above, Below, ECC_Visibility));
	SetVariant(*Floor, ELevelTileVariant::Grate);
	TestFalse(TEXT("A grate lets sight pass"), Fixture.World->LineTraceSingleByChannel(Hit, Above, Below, ECC_Visibility));
	TestTrue(TEXT("... and is thin"), GetBounds(*Floor).Min.Z > -50.0);
	return true;
}

#endif
