// A behaviour one item can replace in another (ItemUpgrades R11): the projectile of a weapon, its explosion. What it holds and
// what it means is up to the ability that asks for it; the build only decides whose replacement counts.

#pragma once

#include "CoreMinimal.h"
#include "ItemBehavior.generated.h"

/** Every struct made of it is a kind of its own: of several replacements of one kind a single one counts (R14). */
USTRUCT()
struct TYPICALSHOOTER_API FItemBehavior
{
	GENERATED_BODY()

	virtual ~FItemBehavior() = default;
};
