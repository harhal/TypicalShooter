// Tests for the look in the layered level builder (bare world): the theme's colours on every piece, its master material
// on the structural pieces, an arena style's material override on its arenas' pieces of that role, the theme's tint on
// the directional light (Run R15-R17, BiomeSettings R4, R7).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelBiomeTestFixture.h"
#include "LevelGen/LevelThemeSettings.h"
#include "RunBuildTestFixture.h"
#include "Engine/DirectionalLight.h"
#include "Engine/StaticMesh.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "LevelGen/LevelTheme.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace RunThemeBuildTest
{
	/** The Theme.Base value on the piece's first material; false if it has none. */
	bool GetBaseColor(const ALevelTileTestPiece& Piece, FLinearColor& OutColor)
	{
		const UMaterialInstanceDynamic* Instance = Cast<UMaterialInstanceDynamic>(Piece.Mesh->GetMaterial(0));
		const FVectorParameterValue* Found = Instance ? Instance->VectorParameterValues.FindByPredicate([](const FVectorParameterValue& Value)
		{
			return Value.ParameterInfo.Name == ULevelThemeSettings::Get().BaseParameter;
		}) : nullptr;
		if (Found)
		{
			OutColor = Found->ParameterValue;
		}
		return Found != nullptr;
	}

	/** Gives the plain pieces a cube, so they have a material slot. */
	void GiveCubes(UWorld& World)
	{
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		World.AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([Cube](AActor* Actor)
		{
			if (ALevelTileTestPiece* Piece = Cast<ALevelTileTestPiece>(Actor))
			{
				Piece->Mesh->SetMobility(EComponentMobility::Movable);
				Piece->Mesh->SetStaticMesh(Cube);
			}
		}));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunBuildThemeAppliedTest, "TypicalShooter.Run.Build.ThemeApplied", RunBuildTest::Flags)
bool FRunBuildThemeAppliedTest::RunTest(const FString& Parameters)
{
	using namespace RunBuildTest;
	ShootingTest::FWorldFixture Fixture(true);
	RunThemeBuildTest::GiveCubes(*Fixture.World);
	const ADirectionalLight* Sun = Fixture.World->SpawnActor<ADirectionalLight>();
	UMaterialInterface* Master = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/DefaultMaterial.DefaultMaterial"));
	UMaterialInterface* ArenaFloor = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/WorldGridMaterial.WorldGridMaterial"));
	if (!TestNotNull(TEXT("Master material"), Master) || !TestNotNull(TEXT("Arena floor material"), ArenaFloor))
	{
		return false;
	}

	ULevelBiome* Biome = MakeBiome();
	ULevelTheme* Theme = NewObject<ULevelTheme>();
	Theme->ThemeMaterial = Master;
	Theme->Colors.bBaseColor = true;
	Theme->Colors.BaseColor = FLinearColor::Red;
	Theme->bLightTint = true;
	Theme->LightTint = FLinearColor(1.f, 0.5f, 0.25f);
	Biome->Theme = Theme;
	FLevelMaterialOverride& Override = LevelBiomeTest::GetArenaStyle(*Biome).MaterialOverrides.AddDefaulted_GetRef();
	Override.Role = ELevelTileRole::Floor;
	Override.Material = ArenaFloor;
	LevelBiomeTest::GetBossArenaStyle(*Biome).MaterialOverrides = LevelBiomeTest::GetArenaStyle(*Biome).MaterialOverrides;
	const ALevelRoomsBuilder* Builder = SpawnBuilder(*Fixture.World, nullptr, Biome, 7);
	const FLevelRoomLayout& Layout = Builder->GetLayout();

	// Floors stand on their cell's centre: the arena style's floor material there, the theme's elsewhere.
	TMap<FVector, bool> ArenaCells;
	for (const FLevelBlock& Block : Layout.Blocks)
	{
		for (const FLevelCell& Cell : Block.Cells)
		{
			ArenaCells.Add(Builder->GetGeometry().GetCellLocation(Cell), Block.IsArena());
		}
	}
	int32 ArenaFloors = 0, OtherFloors = 0, Uncoloured = 0, WrongColour = 0;
	for (const AActor* Actor : Builder->GetPieces())
	{
		const ALevelTileTestPiece* Piece = Cast<ALevelTileTestPiece>(Actor);
		FLinearColor Base;
		if (!Piece || !RunThemeBuildTest::GetBaseColor(*Piece, Base))
		{
			Uncoloured += Piece ? 1 : 0;
			continue;
		}
		WrongColour += Base.Equals(FLinearColor::Red, 0.01f) ? 0 : 1;
		const UMaterialInstanceDynamic* Instance = Cast<UMaterialInstanceDynamic>(Piece->Mesh->GetMaterial(0));
		if (const bool* bArena = ArenaCells.Find(Piece->GetActorLocation()))
		{
			TestTrue(TEXT("Floor material by the cell's block"), Instance->Parent == (*bArena ? ArenaFloor : Master));
			(*bArena ? ArenaFloors : OtherFloors) += 1;
		}
	}
	TestEqual(TEXT("Every piece has the theme's colour"), Uncoloured, 0);
	TestEqual(TEXT("... the same everywhere"), WrongColour, 0);
	TestTrue(TEXT("Arena floors checked"), ArenaFloors > 0);
	TestTrue(TEXT("Other floors checked"), OtherFloors > 0);
	TestTrue(TEXT("The directional light takes the theme's tint"), Sun->GetLightComponent()->LightColor == Theme->LightTint.ToFColor(true));
	return true;
}

#endif
