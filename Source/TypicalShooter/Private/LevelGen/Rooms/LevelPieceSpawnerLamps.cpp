// Lamps of a tile prefab (BiomeSettings R4a): a point light of the theme's light for its kind on every lamp marker.

#include "LevelGen/Rooms/LevelPieceSpawner.h"

#include "Components/PointLightComponent.h"
#include "LevelGen/LevelTheme.h"
#include "LevelGen/Tiles/LevelLampComponent.h"

namespace LevelPieceSpawnerLamps
{
	const FName LightTag(TEXT("LevelThemeLamp"));

	void RemoveLights(AActor& Actor)
	{
		TInlineComponentArray<UPointLightComponent*> Lights(&Actor);
		for (UPointLightComponent* Light : Lights)
		{
			if (Light->ComponentHasTag(LightTag))
			{
				Light->DestroyComponent();
			}
		}
	}

	void AddLight(AActor& Actor, ULevelLampComponent& Marker, const FLevelLampLight& Lamp)
	{
		UPointLightComponent* Light = NewObject<UPointLightComponent>(&Actor);
		Light->ComponentTags.Add(LightTag);
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetupAttachment(&Marker);
		Light->SetLightColor(Lamp.Color);
		Light->SetIntensityUnits(ELightUnits::Lumens);
		Light->SetIntensity(Lamp.Intensity);
		Light->SetAttenuationRadius(Lamp.AttenuationRadius);
		Light->SetCastShadows(Lamp.bCastShadows);
		Light->RegisterComponent();
		Actor.AddInstanceComponent(Light);
	}
}

void FLevelPieceSpawner::ApplyLamps(AActor& Actor, const ULevelTheme* Theme)
{
	LevelPieceSpawnerLamps::RemoveLights(Actor);
	if (!Theme)
	{
		return;
	}
	TInlineComponentArray<ULevelLampComponent*> Markers(&Actor);
	for (ULevelLampComponent* Marker : Markers)
	{
		const FLevelLampLight* Lamp = Theme->Lamps.FindByPredicate([Marker](const FLevelLampLight& Light) { return Light.Kind == Marker->Kind; });
		if (Lamp)
		{
			LevelPieceSpawnerLamps::AddLight(Actor, *Marker, *Lamp);
		}
	}
}
