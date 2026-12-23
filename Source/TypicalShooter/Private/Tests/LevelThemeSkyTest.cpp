// The theme's sky (BiomeSettings R4): the builder puts the sky material on its sky sphere with the theme's zenith /
// horizon colours; a theme without a sky material leaves the map's own sky.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/LevelThemeSettings.h"
#include "RunBuildTestFixture.h"
#include "Components/StaticMeshComponent.h"
#include "LevelGen/LevelTheme.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace LevelThemeSkyTest
{
	ALevelRoomsBuilder* Build(UWorld& World, ULevelBiome* Biome)
	{
		ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Biome = Biome;
		Builder->Seed = 3;
		Builder->FinishSpawning(FTransform::Identity);
		return Builder;
	}

	bool HasColor(const UMaterialInstanceDynamic& Sky, const FName Name, const FLinearColor& Color)
	{
		return Sky.VectorParameterValues.ContainsByPredicate([Name, &Color](const FVectorParameterValue& Value)
		{
			return Value.ParameterInfo.Name == Name && Value.ParameterValue.Equals(Color);
		});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelThemeSkyTest, "TypicalShooter.LevelRooms.ThemeSky", RunBuildTest::Flags)
bool FLevelThemeSkyTest::RunTest(const FString& Parameters)
{
	using namespace LevelThemeSkyTest;
	ShootingTest::FWorldFixture Fixture(true);
	UMaterialInterface* SkyMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/DefaultMaterial.DefaultMaterial"));
	ULevelBiome* Biome = RunBuildTest::MakeBiome();
	ULevelTheme* Theme = NewObject<ULevelTheme>(Biome);
	Theme->Sky.SkyMaterial = SkyMaterial;
	Theme->Sky.bZenithColor = true;
	Theme->Sky.ZenithColor = FLinearColor(0.1f, 0.f, 0.2f);
	Biome->Theme = Theme;

	ALevelRoomsBuilder* Builder = Build(*Fixture.World, Biome);
	const UStaticMeshComponent* Sphere = Builder->GetSkySphere();
	if (!TestNotNull(TEXT("A sky sphere"), Sphere) || !TestTrue(TEXT("... shown"), Sphere->IsVisible()))
	{
		return false;
	}
	TestTrue(TEXT("... a mesh around the level"), Sphere->GetStaticMesh() != nullptr && Sphere->Bounds.SphereRadius > 50000.f);
	TestTrue(TEXT("... no collision"), Sphere->GetCollisionEnabled() == ECollisionEnabled::NoCollision);
	const UMaterialInstanceDynamic* Sky = Cast<UMaterialInstanceDynamic>(Sphere->GetMaterial(0));
	if (TestNotNull(TEXT("... with an instance of the theme's sky material"), Sky))
	{
		TestTrue(TEXT("... of it"), Sky->Parent == SkyMaterial);
		TestTrue(TEXT("... the zenith colour"), HasColor(*Sky, ULevelThemeSettings::Get().ZenithParameter, Theme->Sky.ZenithColor));
		TestFalse(TEXT("... no horizon colour (not set)"), Sky->VectorParameterValues.ContainsByPredicate(
			[](const FVectorParameterValue& Value) { return Value.ParameterInfo.Name == ULevelThemeSettings::Get().HorizonParameter; }));
	}

	Theme->Sky.SkyMaterial.Reset();
	Builder->GenerateAndBuild(3);
	TestTrue(TEXT("Without a sky material the map's own sky"), !Builder->GetSkySphere() || !Builder->GetSkySphere()->IsVisible());
	return true;
}

#endif
