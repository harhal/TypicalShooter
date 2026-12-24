// ALevelRoomsBuilder: the theme's sky (BiomeSettings R4) — a sky sphere around the level with an instance of the sky
// material and the theme's zenith / horizon colours. Runs on every machine with the pieces.

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelTheme.h"
#include "LevelGen/LevelThemeSettings.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace LevelRoomsBuilderSky
{
	UStaticMeshComponent* MakeSphere(AActor& Owner)
	{
		UStaticMeshComponent* Sphere = NewObject<UStaticMeshComponent>(&Owner, NAME_None, RF_Transient);
		Sphere->SetStaticMesh(ULevelThemeSettings::Get().SkyMesh.LoadSynchronous());
		Sphere->SetMobility(EComponentMobility::Movable);
		Sphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Sphere->SetCastShadow(false);
		Sphere->SetAbsolute(true, true, true);
		Sphere->SetWorldScale3D(FVector(ULevelThemeSettings::Get().SkyScale));
		Sphere->SetupAttachment(Owner.GetRootComponent());
		Sphere->RegisterComponent();
		return Sphere;
	}

	void SetColors(UMaterialInstanceDynamic& Sky, const FLevelSkySettings& Settings)
	{
		if (Settings.bZenithColor)
		{
			Sky.SetVectorParameterValue(ULevelThemeSettings::Get().ZenithParameter, Settings.ZenithColor);
		}
		if (Settings.bHorizonColor)
		{
			Sky.SetVectorParameterValue(ULevelThemeSettings::Get().HorizonParameter, Settings.HorizonColor);
		}
	}
}

void ALevelRoomsBuilder::ApplySky()
{
	const ULevelTheme* Theme = Biome ? Biome->Theme.Get() : nullptr;
	UMaterialInterface* Material = Theme ? Theme->Sky.SkyMaterial.LoadSynchronous() : nullptr;
	if (!Material)
	{
		if (SkySphere)
		{
			SkySphere->SetVisibility(false);
		}
		return;
	}
	if (!SkySphere)
	{
		SkySphere = LevelRoomsBuilderSky::MakeSphere(*this);
	}
	UMaterialInstanceDynamic* Sky = UMaterialInstanceDynamic::Create(Material, SkySphere);
	LevelRoomsBuilderSky::SetColors(*Sky, Theme->Sky);
	SkySphere->SetMaterial(0, Sky);
	SkySphere->SetVisibility(true);
}
