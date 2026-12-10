// Tests for tile style assets (LevelTiles R4): a biome / arena style referencing one takes its theme instead of the
// inline one, and the builder paints the level with it.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "RunBuildTestFixture.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Tiles/LevelTileStyle.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesStyleOverridesInlineTest, "TypicalShooter.LevelTiles.StyleOverridesInline", RunBuildTest::Flags)
bool FLevelTilesStyleOverridesInlineTest::RunTest(const FString& Parameters)
{
	UMaterial* Inline = NewObject<UMaterial>();
	UMaterial* FromAsset = NewObject<UMaterial>();
	ULevelTileStyle* Style = NewObject<ULevelTileStyle>();
	Style->Theme.WallMaterial = FromAsset;

	ULevelBiome* Biome = NewObject<ULevelBiome>();
	Biome->Theme.WallMaterial = Inline;
	TestTrue(TEXT("Biome without a style: the inline theme"), Biome->GetTheme().WallMaterial.Get() == Inline);
	Biome->Style = Style;
	TestTrue(TEXT("Biome with a style: the style's theme"), Biome->GetTheme().WallMaterial.Get() == FromAsset);

	ULevelArenaStyle* Arena = NewObject<ULevelArenaStyle>();
	Arena->Theme.WallMaterial = Inline;
	TestTrue(TEXT("Arena style without a tile style: the inline theme"), Arena->GetTheme().WallMaterial.Get() == Inline);
	Arena->TileStyle = Style;
	TestTrue(TEXT("Arena style with a tile style: its theme"), Arena->GetTheme().WallMaterial.Get() == FromAsset);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesStyleBuiltTest, "TypicalShooter.LevelTiles.StyleBuilt", RunBuildTest::Flags)
bool FLevelTilesStyleBuiltTest::RunTest(const FString& Parameters)
{
	using namespace RunBuildTest;
	ShootingTest::FWorldFixture Fixture(true);
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* WallMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/DefaultMaterial.DefaultMaterial"));
	if (!TestNotNull(TEXT("Cube"), Cube) || !TestNotNull(TEXT("Material"), WallMaterial))
	{
		return false;
	}
	Fixture.World->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([Cube](AActor* Actor)
	{
		if (AStaticMeshActor* Mesh = Cast<AStaticMeshActor>(Actor))
		{
			Mesh->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Mesh->GetStaticMeshComponent()->SetStaticMesh(Cube);
		}
	}));

	ULevelTileStyle* BiomeStyle = NewObject<ULevelTileStyle>();
	BiomeStyle->Theme.WallMaterial = WallMaterial;
	BiomeStyle->Theme.bBaseColor = true;
	ULevelTileStyle* ArenaTiles = NewObject<ULevelTileStyle>();
	ArenaTiles->Theme.bLightTint = true;
	ArenaTiles->Theme.LightTint = FLinearColor::Green;
	ULevelBiome* Biome = MakeBiome();
	Biome->Style = BiomeStyle;
	ULevelArenaStyle* Arena = NewObject<ULevelArenaStyle>();
	Arena->TileStyle = ArenaTiles;
	FLevelArenaStyleEntry Entry;
	Entry.Style = Arena;
	Biome->Rooms.BigArenaStyles = {Entry};
	const ALevelRoomsBuilder* Builder = SpawnBuilder(*Fixture.World, nullptr, Biome, 7);

	int32 StyledWalls = 0, ArenaLights = 0;
	for (const AActor* Actor : Builder->GetPieces())
	{
		if (const APointLight* Light = Cast<APointLight>(Actor))
		{
			ArenaLights += Light->PointLightComponent->LightColor == FLinearColor::Green.ToFColor(true) ? 1 : 0;
		}
		else if (const AStaticMeshActor* Piece = Cast<AStaticMeshActor>(Actor))
		{
			const UMaterialInstanceDynamic* Instance = Cast<UMaterialInstanceDynamic>(Piece->GetStaticMeshComponent()->GetMaterial(0));
			StyledWalls += Instance && Instance->Parent == WallMaterial ? 1 : 0;
		}
	}
	TestTrue(TEXT("Walls take the biome style's material"), StyledWalls > 0);
	TestTrue(TEXT("Arenas light up in their tile style's tint"), ArenaLights > 0);
	return true;
}

#endif
