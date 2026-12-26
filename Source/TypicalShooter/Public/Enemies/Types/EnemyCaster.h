// The caster enemy (enemy tactics R19): mid range, no gun. Its mark - a zone under the player that drives them out of cover -
// is an ability (UEnemyMarkAbility) its behaviour tree uses; this class carries the sign every client sees
// and what its body shows.

#pragma once

#include "Enemies/EnemyCharacter.h"
#include "EnemyCaster.generated.h"

class UEnemyBodyStateComponent;
class UEnemyTelegraphComponent;

UCLASS()
class TYPICALSHOOTER_API AEnemyCaster : public AEnemyCharacter
{
	GENERATED_BODY()

public:
	AEnemyCaster();

	UEnemyTelegraphComponent* GetTelegraph() const { return Telegraph; }
	UEnemyBodyStateComponent* GetBody() const { return Body; }

	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Enemy|Caster")
	TObjectPtr<UEnemyTelegraphComponent> Telegraph;

	/** What its look follows (caster body R10-R12). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Caster", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UEnemyBodyStateComponent> Body;
};
