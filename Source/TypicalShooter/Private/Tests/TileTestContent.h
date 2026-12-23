// The grey prefab of a tile role or a slot kind (the template set's first one), for tests that need a real one.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/Tiles/LevelSlotObject.h"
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

	/** Its first mesh put together in the blueprint. */
	inline UStaticMeshComponent* GetBody(const AActor& Actor)
	{
		TInlineComponentArray<UStaticMeshComponent*> Meshes(&Actor);
		UStaticMeshComponent** Found = Meshes.FindByPredicate([](const UStaticMeshComponent* Mesh) { return Mesh->CreationMethod == EComponentCreationMethod::SimpleConstructionScript; });
		return Found ? *Found : nullptr;
	}

	inline UClass* GetSlotPrefab(const ELevelSlotKind Kind)
	{
		const ULevelTileSet* Set = GetDefault<ULevelGenSettings>()->TemplateTileSet.LoadSynchronous();
		const FLevelSlotObjectEntry* Entry = Set ? Set->SlotObjects.FindByPredicate([Kind](const FLevelSlotObjectEntry& Each) { return Each.Object && Each.Object->Kind == Kind; }) : nullptr;
		return Entry ? Entry->Object->Prefab.LoadSynchronous() : nullptr;
	}

	/** The slot object as the game has it: values and behaviour of its blueprint. */
	template <typename T>
	T* SpawnSlotObject(UWorld& World, const ELevelSlotKind Kind, const FVector& At = FVector::ZeroVector)
	{
		return World.SpawnActor<T>(GetSlotPrefab(Kind), At, FRotator::ZeroRotator);
	}

	inline UClass* GetPrefab(const ELevelTileRole Role)
	{
		// Only elevator styles have exits: the grey one's set.
		const ULevelTileSet* Set = Role == ELevelTileRole::Exit
			? LoadObject<ULevelTileSet>(nullptr, TEXT("/Game/Levels/TileSets/Common/Common/Elevator_Grey/DA_TileSet_Elevator_Grey.DA_TileSet_Elevator_Grey"))
			: GetDefault<ULevelGenSettings>()->TemplateTileSet.LoadSynchronous();
		const FLevelTileSetRole* Group = Set ? Set->FindRole(Role) : nullptr;
		const ULevelTile* Tile = Group && !Group->Entries.IsEmpty() ? Group->Entries[0].Tile.Get() : nullptr;
		return Tile ? Tile->Prefab.LoadSynchronous() : nullptr;
	}

	/** The tile as the game has it, its grey prefab; SetUp runs before its construction script. */
	template <typename T>
	T* SpawnTile(UWorld& World, const ELevelTileRole Role, const FTransform& At, TFunctionRef<void(T&)> SetUp)
	{
		T* Tile = World.SpawnActorDeferred<T>(GetPrefab(Role), At);
		SetUp(*Tile);
		Tile->FinishSpawning(At);
		return Tile;
	}
}

#endif
