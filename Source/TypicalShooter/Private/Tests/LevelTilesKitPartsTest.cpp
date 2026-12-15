// Tests for art kit meshes on grey box prefabs (SlumsBiome R2).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "LevelGen/GreyBox/LevelGreyProp.h"
#include "LevelGen/LevelThemeColors.h"

namespace LevelTilesKitPartsTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	const TCHAR* SpherePath = TEXT("/Engine/BasicShapes/Sphere.Sphere");

	TArray<UStaticMeshComponent*> FindSpheres(const AActor& Actor)
	{
		TArray<UStaticMeshComponent*> Meshes;
		Actor.GetComponents(Meshes);
		Meshes.RemoveAll([](const UStaticMeshComponent* Mesh) { return Mesh->GetStaticMesh()->GetPathName() != SpherePath; });
		return Meshes;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesKitPartsBuiltTest, "TypicalShooter.LevelTiles.KitPartsBuilt", LevelTilesKitPartsTest::Flags)
bool FLevelTilesKitPartsBuiltTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesKitPartsTest;
	ShootingTest::FWorldFixture Fixture;
	ALevelGreyProp* Prop = Fixture.World->SpawnActorDeferred<ALevelGreyProp>(ALevelGreyProp::StaticClass(), FTransform::Identity);
	const TSoftObjectPtr<UStaticMesh> Sphere{FSoftObjectPath(SpherePath)};
	const FTransform Placed(FRotator(0.0, 90.0, 0.0), FVector(10.0, 20.0, 30.0), FVector(2.0));
	Prop->KitParts.Add({Sphere, Placed, true, true});
	Prop->KitParts.Add({Sphere, FTransform(FVector(0.0, 0.0, 200.0)), false, false});
	Prop->FinishSpawning(FTransform::Identity);

	TArray<UStaticMeshComponent*> Spheres = FindSpheres(*Prop);
	if (!TestEqual(TEXT("A component per kit part"), Spheres.Num(), 2))
	{
		return false;
	}
	Spheres.Sort([](const UStaticMeshComponent& A, const UStaticMeshComponent& B) { return A.GetRelativeLocation().Z < B.GetRelativeLocation().Z; });
	TestTrue(TEXT("The part stands where it is placed"), Spheres[0]->GetRelativeTransform().Equals(Placed));
	TestTrue(TEXT("A kept part is tagged"), Spheres[0]->ComponentHasTag(FLevelThemeColors::KeepMaterialTag));
	TestFalse(TEXT("A themed part is not tagged"), Spheres[1]->ComponentHasTag(FLevelThemeColors::KeepMaterialTag));
	TestEqual(TEXT("A colliding part blocks"), Spheres[0]->GetCollisionEnabled(), ECollisionEnabled::QueryAndPhysics);
	TestEqual(TEXT("A part without collision does not"), Spheres[1]->GetCollisionEnabled(), ECollisionEnabled::NoCollision);

	Prop->RerunConstructionScripts();
	TestEqual(TEXT("Rebuilding replaces the parts"), FindSpheres(*Prop).Num(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesKitPropWithoutBoxTest, "TypicalShooter.LevelTiles.KitPropWithoutBox", LevelTilesKitPartsTest::Flags)
bool FLevelTilesKitPropWithoutBoxTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesKitPartsTest;
	ShootingTest::FWorldFixture Fixture;
	ALevelGreyProp* Prop = Fixture.World->SpawnActorDeferred<ALevelGreyProp>(ALevelGreyProp::StaticClass(), FTransform::Identity);
	Prop->Size = FVector::ZeroVector;
	Prop->KitParts.Add({TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(SpherePath)), FTransform::Identity, true, true});
	Prop->FinishSpawning(FTransform::Identity);
	TArray<UStaticMeshComponent*> Meshes;
	Prop->GetComponents(Meshes);
	TestEqual(TEXT("Only the kit part: a zero-size prop has no box"), Meshes.Num(), 1);
	return true;
}

#endif
