// Walking the components of a tile prefab from its class, without spawning it (PuzzleSlots R2, LevelGenerationRules B4).

#pragma once

#include "CoreMinimal.h"

class UActorComponent;

namespace LevelTileComponents
{
	/** Visits each native and blueprint component template of Prefab (with overrides) with its transform in the prefab's frame. */
	TYPICALSHOOTER_API void ForEach(const UClass* Prefab, TFunctionRef<void(const UActorComponent& Component, const FTransform& Transform)> Visit);

	/** Transforms of Prefab's components of type T, in the prefab's frame. */
	template <typename T>
	TArray<FTransform> CollectTransforms(const UClass* Prefab)
	{
		TArray<FTransform> Result;
		ForEach(Prefab, [&Result](const UActorComponent& Component, const FTransform& Transform)
		{
			if (Component.IsA<T>())
			{
				Result.Add(Transform);
			}
		});
		return Result;
	}
}
