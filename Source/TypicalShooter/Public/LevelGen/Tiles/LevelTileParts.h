// Turning groups of a tile prefab's parts on and off: a group is a scene component, its parts what hangs under it.

#pragma once

#include "CoreMinimal.h"

class UPrimitiveComponent;
class USceneComponent;

namespace LevelTileParts
{
	TYPICALSHOOTER_API void ForEach(const USceneComponent& Group, TFunctionRef<void(UPrimitiveComponent& Part)> Visit);

	/** Shown parts get back the visibility and collision they have in the blueprint; the others are neither seen nor hit. */
	TYPICALSHOOTER_API void SetShown(const USceneComponent& Group, bool bShown);
}
