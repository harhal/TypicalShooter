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

	/** How far the bucket goes down when it is lowered, from where the blueprint puts it. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Centaur")
	FVector BucketLoweredOffset = FVector::ZeroVector;

	/** How long a broken ram stuns it. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Centaur", meta = (ClampMin = "0", Units = "s"))
	float StunTime = 0.f;

	/**
	 * Server: stuns it for StunTime (R17): what it was doing breaks off, the bucket falls to the floor, it neither walks nor
	 * turns; then it takes the bucket up again. Stunned is IsStaggered. False for the dead and while it is stunned: a stun is
	 * not made longer.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Centaur")
	bool Stun();

	/** Every machine: a stun began or ended. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Centaur")
	void OnStunChanged(bool bStunned);

	/** The bucket in its hands: a shield, raised it covers the body and hides the tanks from the front (R5, R5a). */
	UFUNCTION(BlueprintPure, Category = "Centaur")
	class UEnemyBodyPartComponent* GetBucket() const { return Bucket; }

	UFUNCTION(BlueprintPure, Category = "Centaur")
	bool IsBucketRaised() const { return bBucketRaised; }

	/** Server: raise or lower the bucket (R6). Returns whether it moved; the dead do not move it. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Centaur")
	bool SetBucketRaised(bool bRaised);

	/** Every machine: the bucket went up or down. bInstant: it was so before the centaur appeared here. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Centaur")
	void OnBucketMoved(bool bRaised, bool bInstant);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

#if WITH_EDITOR
	/** Damage does not stagger it, it does not retreat or hide, its bucket goes down, a stun lasts. */
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void OnRep_BucketRaised();

	void PlaceBucket() const;
	void HandleStaggered(const FGameplayTag Tag, int32 Count);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Centaur", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UEnemyBodyPartComponent> Bucket;

	UPROPERTY(ReplicatedUsing = OnRep_BucketRaised)
	bool bBucketRaised = true;
};
