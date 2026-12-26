// The hacker enemy (enemy tactics R16): mid range, takes cover like the shooter, no gun. Its channel is an ability
// (UEnemyChannelAbility) its behaviour tree uses; this class carries what every client sees of it - the sign and the beam to
// the player - and what its body shows.

#pragma once

#include "Enemies/EnemyCharacter.h"
#include "EnemyHacker.generated.h"

class UEnemyBeamComponent;
class UEnemyBodyStateComponent;
class UEnemyTelegraphComponent;

UCLASS()
class TYPICALSHOOTER_API AEnemyHacker : public AEnemyCharacter
{
	GENERATED_BODY()

public:
	AEnemyHacker();

	UFUNCTION(BlueprintPure, Category = "Enemy|Hacker")
	bool IsChanneling() const;

	UEnemyTelegraphComponent* GetTelegraph() const { return Telegraph; }
	UEnemyBeamComponent* GetBeam() const { return Beam; }
	UEnemyBodyStateComponent* GetBody() const { return Body; }

	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Enemy|Hacker")
	TObjectPtr<UEnemyTelegraphComponent> Telegraph;

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Hacker")
	TObjectPtr<UEnemyBeamComponent> Beam;

	/** What its look follows (hacker body R7, R11, R17). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Hacker", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UEnemyBodyStateComponent> Body;
};
