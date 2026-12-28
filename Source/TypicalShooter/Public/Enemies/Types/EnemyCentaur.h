// The boss of the run's first level, HC-CENTAUR / EX-17 (Docs/Features/BossCentaur.md): a robot centaur twice as tall as the
// player. It turns slowly, so one can get to the tanks on its back, hits do not stagger it and its head
// is armoured: no weak spot there (R2, R4, R16).

#pragma once

#include "CoreMinimal.h"
#include "Enemies/EnemyCharacter.h"
#include "EnemyCentaur.generated.h"

UCLASS()
class TYPICALSHOOTER_API AEnemyCentaur : public AEnemyCharacter
{
	GENERATED_BODY()

public:
	AEnemyCentaur(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

#if WITH_EDITOR
	/** Damage does not stagger it, it does not retreat or hide. */
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
