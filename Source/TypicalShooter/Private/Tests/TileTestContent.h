// The grey prefab of a tile role (the template set's first tile of it), for tests that need a real one.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "StateIndicators/StateIndicatorComponent.h"

namespace TileTestContent
{
	/** Prefab has meshes and all of them are components of its blueprint: none is made by code, but the cubes a lamp row draws itself with. */
	inline bool IsPutTogetherInBlueprint(UWorld& World, UClass* Prefab)
	{
		AActor* Actor = Prefab ? World.SpawnActor<AActor>(Prefab, FTransform::Identity) : nullptr;
		if (!Actor)
		{
			return false;
		}
		TInlineComponentArray<UStaticMeshComponent*> Meshes(Actor);
		Meshes.RemoveAll([](const UStaticMeshComponent* Mesh) { return Mesh->GetAttachParent() && Mesh->GetAttachParent()->IsA<UStateIndicatorComponent>(); });
		const bool bBlueprint = !Meshes.IsEmpty() && !Meshes.ContainsByPredicate([](const UStaticMeshComponent* Mesh)
		{
			return Mesh->CreationMethod != EComponentCreationMethod::SimpleConstructionScript;
		});
		Actor->Destroy();
		return bBlueprint;
	}

	inline UClass* GetPrefab(const ELevelTileRole Role)
	{
		const ULevelTileSet* Set = GetDefault<ULevelGenSettings>()->TemplateTileSet.LoadSynchronous();
		const FLevelTileSetRole* Group = Set ? Set->FindRole(Role) : nullptr;
		const ULevelTile* Tile = Group && !Group->Entries.IsEmpty() ? Group->Entries[0].Tile.Get() : nullptr;
		return Tile ? Tile->Prefab.LoadSynchronous() : nullptr;
	}
}

#endif
