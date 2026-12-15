// The theme lights its lamps and names its door (BiomeSettings R4, R4a): a point light of the kind's light on every lamp
// marker of a piece, none for a kind without light; every door of the level of the theme's door class.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelBiomeTestFixture.h"
#include "LevelThemeTestDoor.h"
#include "RunBuildTestFixture.h"
#include "Components/PointLightComponent.h"
#include "LevelGen/LevelTheme.h"
#include "LevelGen/Rooms/LevelPieceSpawner.h"
#include "LevelGen/Tiles/LevelLampComponent.h"

namespace LevelThemeLampsTest
{
	ULevelLampComponent* AddMarker(AActor& Actor, const ELevelLampKind Kind, const FVector& Location)
	{
		ULevelLampComponent* Marker = NewObject<ULevelLampComponent>(&Actor);
		Marker->Kind = Kind;
		Marker->SetupAttachment(Actor.GetRootComponent());
		Marker->SetRelativeLocation(Location);
		Marker->RegisterComponent();
		return Marker;
	}

	TArray<UPointLightComponent*> GetLights(const AActor& Actor)
	{
		TInlineComponentArray<UPointLightComponent*> Lights(&Actor);
		return TArray<UPointLightComponent*>(Lights);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelThemeLampsTest, "TypicalShooter.LevelRooms.ThemeLamps", RunBuildTest::Flags)
bool FLevelThemeLampsTest::RunTest(const FString& Parameters)
{
	using namespace LevelThemeLampsTest;
	ShootingTest::FWorldFixture Fixture;
	AActor* Piece = Fixture.World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity);
	USceneComponent* Root = NewObject<USceneComponent>(Piece);
	Piece->SetRootComponent(Root);
	Root->RegisterComponent();
	const ULevelLampComponent* Ceiling = AddMarker(*Piece, ELevelLampKind::Ceiling, FVector(0.0, 0.0, 400.0));
	AddMarker(*Piece, ELevelLampKind::Backrooms, FVector(100.0, 0.0, 200.0));

	ULevelTheme* Theme = NewObject<ULevelTheme>();
	FLevelLampLight& Light = Theme->Lamps.AddDefaulted_GetRef();
	Light.Kind = ELevelLampKind::Ceiling;
	Light.Color = FLinearColor(1.f, 0.5f, 0.2f);
	Light.Intensity = 2500.f;
	Light.AttenuationRadius = 800.f;

	FLevelPieceSpawner::ApplyLamps(*Piece, Theme);
	TArray<UPointLightComponent*> Lights = GetLights(*Piece);
	if (!TestEqual(TEXT("A light on the lit kind's marker only"), Lights.Num(), 1))
	{
		return false;
	}
	TestTrue(TEXT("... at the marker"), Lights[0]->GetComponentLocation().Equals(Ceiling->GetComponentLocation(), 1.0));
	TestTrue(TEXT("... the theme's colour"), Lights[0]->GetLightColor().Equals(Light.Color, 0.02f));
	TestEqual(TEXT("... its intensity"), Lights[0]->Intensity, 2500.f);
	TestEqual(TEXT("... its radius"), Lights[0]->AttenuationRadius, 800.f);
	FLevelPieceSpawner::ApplyLamps(*Piece, Theme);
	TestEqual(TEXT("Applying again keeps one light per marker"), GetLights(*Piece).Num(), 1);
	FLevelPieceSpawner::ApplyLamps(*Piece, nullptr);
	TestEqual(TEXT("No theme: dark"), GetLights(*Piece).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelThemeDoorTest, "TypicalShooter.LevelRooms.ThemeDoor", RunBuildTest::Flags)
bool FLevelThemeDoorTest::RunTest(const FString& Parameters)
{
	ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = RunBuildTest::MakeBiome();
	ULevelTheme* Theme = NewObject<ULevelTheme>(Biome);
	Theme->DoorClass = ALevelThemeTestDoor::StaticClass();
	Biome->Theme = Theme;
	ALevelRoomsBuilder* Builder = Fixture.World->SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
	Builder->Biome = Biome;
	Builder->Seed = 5;
	Builder->FinishSpawning(FTransform::Identity);
	int32 Doors = 0;
	for (const ALevelDoor* Door : Builder->GetDoors())
	{
		if (Door)
		{
			++Doors;
			TestTrue(TEXT("Every door is the theme's door"), Door->IsA<ALevelThemeTestDoor>());
		}
	}
	TestTrue(TEXT("The level has doors"), Doors > 0);
	return true;
}

#endif
