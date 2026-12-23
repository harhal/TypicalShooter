// The lamp rows in a level object's blueprint (StateIndicators R6, TileStates R38): found by class, whatever their number.

#pragma once

#include "CoreMinimal.h"

class AActor;
class ULevelPowerLampsComponent;
class ULevelStateComponent;
class UStateIndicatorComponent;
enum class EStateIndicator : uint8;

namespace LevelObjectLamps
{
	/** Rows showing the object's own state. */
	TYPICALSHOOTER_API TArray<UStateIndicatorComponent*> GetStateRows(const AActor& Object);

	/** Rows showing its sources of power. */
	TYPICALSHOOTER_API TArray<ULevelPowerLampsComponent*> GetPowerRows(const AActor& Object);

	TYPICALSHOOTER_API void ShowState(const AActor& Object, EStateIndicator State);

	/** The power rows show the sources of States from now on. */
	TYPICALSHOOTER_API void FollowSources(const AActor& Object, ULevelStateComponent& States);
}
