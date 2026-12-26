// The hacker enemy (enemy tactics R16, R25): mid range, takes cover like the shooter, no gun. Its channel is an ability
// (UEnemyChannelAbility) its behaviour tree uses; this class carries what every client sees of it - the sign and the beam to
// the player - and the antenna (core), a hit on which breaks the channel.

#pragma once

#include "Enemies/EnemyCharacter.h"
#include "EnemyHacker.generated.h"

class UEnemyBeamComponent;
class UEnemyTelegraphComponent;
class UEnemyWeakSpotComponent;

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
	UEnemyWeakSpotComponent* GetAntenna() const { return Antenna; }

	virtual void ReactToWeakSpotHit(const UEnemyWeakSpotComponent& Spot, const FVector& Location) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Enemy|Hacker")
	TObjectPtr<UEnemyTelegraphComponent> Telegraph;

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Hacker")
	TObjectPtr<UEnemyBeamComponent> Beam;

	/** Its core weak spot (R25): a hit breaks the channel. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Hacker", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UEnemyWeakSpotComponent> Antenna;
};
