// The caster enemy (enemy tactics R19): mid range, no gun. Its mark - a zone under the player that drives them out of cover -
// is an ability (UEnemyMarkAbility) its behaviour tree uses; this class carries the sign every client sees.

#pragma once

#include "Enemies/EnemyCharacter.h"
#include "EnemyCaster.generated.h"

class UEnemyTelegraphComponent;

UCLASS()
class TYPICALSHOOTER_API AEnemyCaster : public AEnemyCharacter
{
	GENERATED_BODY()

public:
	AEnemyCaster();

	UEnemyTelegraphComponent* GetTelegraph() const { return Telegraph; }

private:
	UPROPERTY(VisibleAnywhere, Category = "Enemy|Caster")
	TObjectPtr<UEnemyTelegraphComponent> Telegraph;
};
