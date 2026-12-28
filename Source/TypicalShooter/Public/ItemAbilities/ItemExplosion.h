// How the shots of a weapon explode instead of its own way (ItemUpgrades R11): a behaviour that an upgrade gives to its base. The
// damage and the radius are the weapon's properties.

#pragma once

#include "CoreMinimal.h"
#include "ItemBuild/ItemBehavior.h"
#include "Shooting/ShotExplosion.h"
#include "ItemExplosion.generated.h"

USTRUCT(BlueprintType, meta = (DisplayName = "Explosion"))
struct TYPICALSHOOTER_API FItemExplosion : public FItemBehavior
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion", meta = (ExcludeBaseStruct))
	TInstancedStruct<FExplosionBehavior> Behavior;
};
