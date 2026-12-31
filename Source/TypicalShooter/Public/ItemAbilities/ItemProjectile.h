// What a weapon fires instead of its own projectile (ItemUpgrades R11): a behaviour that an upgrade gives to its base.

#pragma once

#include "CoreMinimal.h"
#include "ItemBuild/ItemBehavior.h"
#include "ItemProjectile.generated.h"

class AShotProjectile;

USTRUCT(BlueprintType, meta = (DisplayName = "Projectile"))
struct TYPICALSHOOTER_API FItemProjectile : public FItemBehavior
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Projectile")
	TSubclassOf<AShotProjectile> ProjectileClass;
};
