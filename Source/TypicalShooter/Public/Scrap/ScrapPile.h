// What is left of a robot (DeathEffects R6-R10): a pile of its parts on the floor. It lies until somebody takes it; the
// blueprint of each kind of robot gives the looks. Placed by the server, seen by everybody.

#pragma once

#include "GameFramework/Actor.h"
#include "ScrapPile.generated.h"

class UStaticMeshComponent;

UCLASS(Abstract, Blueprintable)
class TYPICALSHOOTER_API AScrapPile : public AActor
{
	GENERATED_BODY()

public:
	AScrapPile();

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

private:
	/** The parts as they lie, its origin on the floor. */
	UPROPERTY(VisibleAnywhere, Category = "Scrap")
	TObjectPtr<UStaticMeshComponent> Body;
};
