// Tests for the visual theme in the layered level builder (bare world): the biome's theme on every piece, the blended
// arena style's theme on the arena's pieces, the biome's tint on the directional light, an arena light in the style's
// tint (Run R15-R17).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "RunBuildTestFixture.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace RunThemeBuildTest
{
	/** The Theme.Base value on the piece's first material; false if it has none. */
	bool GetBaseColor(const AStaticMeshActor& Piece, FLinearColor& OutColor)
	{
		const UMaterialInstanceDynamic* Instance = Cast<UMaterialInstanceDynamic>(Piece.GetStaticMeshComponent()->GetMaterial(0));
		const FVectorParameterValue* Found = Instance ? Instance->VectorParameterValues.FindByPredicate([](const FVectorParameterValue& Value)
		{
			return Value.ParameterInfo.Name == FLevelVisualTheme::BaseParameter;
		}) : nullptr;
		if (Found)
		{
			OutColor = Found->ParameterValue;
		}
		return Found != nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunBuildThemeAppliedTest, "TypicalShooter.Run.Build.ThemeApplied", RunBuildTest::Flags)
bool FRunBuildThemeAppliedTest::RunTest(const FString& Parameters)
{
	using namespace RunBuildTest;
	ShootingTest::FWorldFixture Fixture(true);
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* WallMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/DefaultMaterial.DefaultMaterial"));
	if (!TestNotNull(TEXT("Cube"), Cube) || !TestNotNull(TEXT("Material"), WallMaterial))
	{
		return false;
	}
	// The test pieces are bare static mesh actors: give them a mesh so they have a material slot.
	Fixture.World->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([Cube](AActor* Actor)
	{
		if (AStaticMeshActor* Mesh = Cast<AStaticMeshActor>(Actor))
		{
			Mesh->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Mesh->GetStaticMeshComponent()->SetStaticMesh(Cube);
		}
	}));
	const ADirectionalLight* Sun = Fixture.World->SpawnActor<ADirectionalLight>();

	ULevelBiome* Biome = MakeBiome();
	Biome->Theme.bBaseColor = true;
	Biome->Theme.BaseColor = FLinearColor::Red;
	Biome->Theme.bLightTint = true;
	Biome->Theme.LightTint = FLinearColor(1.f, 0.5f, 0.25f);
	Biome->Theme.WallMaterial = WallMaterial;
	ULevelArenaStyle* Style = NewObject<ULevelArenaStyle>();
	Style->Theme.bBaseColor = true;
	Style->Theme.BaseColor = FLinearColor::Blue;
	Style->Theme.bLightTint = true;
	Style->Theme.LightTint = FLinearColor::Green;
	Style->BlendWeight = 1.f;
	FLevelArenaStyleEntry Entry;
	Entry.Style = Style;
	Biome->Rooms.BigArenaStyles = {Entry};
	Biome->Rooms.SmallArenaStyles = {Entry};
	const ALevelRoomsBuilder* Builder = SpawnBuilder(*Fixture.World, nullptr, Biome, 7);
	const FLevelRoomLayout& Layout = Builder->GetLayout();

	// Floors (and ramps) stand on their cell's centre: the arena's blended colour there, the biome's elsewhere.
	TMap<FVector, bool> ArenaCells;
	for (const FLevelBlock& Block : Layout.Blocks)
	{
		for (const FLevelCell& Cell : Block.Cells)
		{
			ArenaCells.Add(Builder->GetGeometry().GetCellLocation(Cell), Block.IsArena());
		}
	}
	int32 ArenaFloors = 0, OtherFloors = 0, WallMaterialPieces = 0, ArenaLights = 0, Uncoloured = 0;
	for (const AActor* Actor : Builder->GetPieces())
	{
		if (const APointLight* Light = Cast<APointLight>(Actor))
		{
			ArenaLights += Light->PointLightComponent->LightColor == FLinearColor::Green.ToFColor(true) ? 1 : 0;
			continue;
		}
		const AStaticMeshActor* Piece = Cast<AStaticMeshActor>(Actor);
		FLinearColor Base;
		if (!Piece || !RunThemeBuildTest::GetBaseColor(*Piece, Base))
		{
			Uncoloured += Piece ? 1 : 0;
			continue;
		}
		const UMaterialInstanceDynamic* Instance = Cast<UMaterialInstanceDynamic>(Piece->GetStaticMeshComponent()->GetMaterial(0));
		WallMaterialPieces += Instance->Parent == WallMaterial ? 1 : 0;
		if (const bool* bArena = ArenaCells.Find(Piece->GetActorLocation()))
		{
			TestTrue(TEXT("Floor colour by the cell's block"), Base.Equals(*bArena ? FLinearColor::Blue : FLinearColor::Red, 0.01f));
			(*bArena ? ArenaFloors : OtherFloors) += 1;
		}
	}
	int32 ArenaCount = 0;
	for (const FLevelBlock& Block : Layout.Blocks)
	{
		ArenaCount += Block.IsArena() ? 1 : 0;
	}
	TestEqual(TEXT("Every piece has the theme's colour"), Uncoloured, 0);
	TestTrue(TEXT("Arena floors themed"), ArenaFloors > 0);
	TestTrue(TEXT("Other floors themed"), OtherFloors > 0);
	TestTrue(TEXT("Walls take the biome's material"), WallMaterialPieces > 0);
	TestEqual(TEXT("A light in the style's tint per arena"), ArenaLights, ArenaCount);
	TestTrue(TEXT("The directional light takes the biome's tint"), Sun->GetLightComponent()->LightColor == Biome->Theme.LightTint.ToFColor(true));
	return true;
}

#endif
