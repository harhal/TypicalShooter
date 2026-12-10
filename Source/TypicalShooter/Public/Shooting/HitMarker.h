// What the shooter sees at the crosshair for one projectile hit (enemy tactics R26): a plain hit, a weak spot hit and
// a crit (rolled at the shot) are told apart. Sent by the server to the shooter's client (UHitMarkerComponent).

#pragma once

#include "CoreMinimal.h"
#include "HitMarker.generated.h"

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FHitMarker
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Hit Marker")
	bool bWeakSpot = false;

	UPROPERTY(BlueprintReadOnly, Category = "Hit Marker")
	bool bCrit = false;
};
