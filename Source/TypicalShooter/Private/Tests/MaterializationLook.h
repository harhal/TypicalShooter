// What the materialization circle does to the looks of its actor (Docs/Features/Materialization.md R3, R7, R15): read from the
// parameters of the body's materials and the visibility of its parts, so it needs no renderer.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/MeshComponent.h"
#include "EngineUtils.h"
#include "Materialization/MaterializationSettings.h"
#include "Materials/MaterialInterface.h"

namespace MaterializationLook
{
	inline float ReadScalar(const UMaterialInterface& Material, const TCHAR* Name)
	{
		float Value = 0.f;
		Material.GetScalarParameterValue(FHashedMaterialParameterInfo(Name), Value);
		return Value;
	}

	/** Some material of the part knows how to be cut. */
	inline bool IsCut(const UMeshComponent& Part)
	{
		return Part.GetMaterials().ContainsByPredicate([](const UMaterialInterface* Material) { return Material && ReadScalar(*Material, TEXT("MaterializeCell")) > 0.f; });
	}

	/** The parts of Actor that are seen. */
	inline TArray<UMeshComponent*> FindParts(const AActor& Actor)
	{
		TArray<UMeshComponent*> Parts;
		Actor.GetComponents(Parts);
		Parts.RemoveAll([](const UMeshComponent* Part) { return !Part->IsVisible() || Part->GetNumMaterials() == 0; });
		return Parts;
	}

	/** The circle that stands by Actor, or none. */
	inline AActor* FindCircle(const AActor& Actor)
	{
		const UClass* Class = GetDefault<UMaterializationSettings>()->CircleClass.LoadSynchronous();
		for (TActorIterator<AActor> It(Actor.GetWorld()); It && Class; ++It)
		{
			if (It->IsA(Class) && It->GetOwner() == &Actor)
			{
				return *It;
			}
		}
		return nullptr;
	}
}

#endif
