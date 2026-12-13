// Tests for meshes that keep their own materials under a level theme (SlumsBiome R1).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "LevelGen/LevelVisualTheme.h"
#include "LevelGen/Rooms/LevelPieceSpawner.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace LevelTilesThemeKeepTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	UStaticMeshComponent* AddCube(AActor& Actor, UMaterialInterface* Material)
	{
		UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(&Actor);
		Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		Mesh->SetMaterial(0, Material);
		Mesh->RegisterComponent();
		Actor.AddInstanceComponent(Mesh);
		return Mesh;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesThemeKeepsTaggedTest, "TypicalShooter.LevelTiles.ThemeKeepsTagged", LevelTilesThemeKeepTest::Flags)
bool FLevelTilesThemeKeepsTaggedTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesThemeKeepTest;
	ShootingTest::FWorldFixture Fixture;
	AActor* Actor = Fixture.World->SpawnActor<AActor>();
	UMaterial* Own = NewObject<UMaterial>();
	UStaticMeshComponent* Themed = AddCube(*Actor, Own);
	UStaticMeshComponent* Kept = AddCube(*Actor, Own);
	Kept->ComponentTags.Add(FLevelVisualTheme::KeepMaterialTag);

	FLevelVisualTheme Theme;
	UMaterial* WallMaterial = NewObject<UMaterial>();
	Theme.WallMaterial = WallMaterial;
	Theme.bBaseColor = true;
	Theme.BaseColor = FLinearColor::Red;
	FLevelPieceSpawner::ApplyTheme(*Actor, ELevelTileRole::Wall, Theme);

	const UMaterialInstanceDynamic* Instance = Cast<UMaterialInstanceDynamic>(Themed->GetMaterial(0));
	TestTrue(TEXT("The untagged mesh takes the theme's material, tinted"), Instance && Instance->Parent == WallMaterial);
	TestTrue(TEXT("The tagged mesh keeps its own material, untinted"), Kept->GetMaterial(0) == Own);
	return true;
}

#endif
