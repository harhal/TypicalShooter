// The boss of the run's first level, HC-CENTAUR / EX-17 (Docs/Features/BossCentaur.md): a robot centaur twice as tall as the
// player. It turns slowly, so one can get to the tanks on its back, hits do not stagger it and its head
// is armoured: no weak spot there (R2, R4, R16).

#pragma once

#include "CoreMinimal.h"
#include "Carry/CarriableHolder.h"
#include "Enemies/EnemyCharacter.h"
#include "InteractionComponent.h"
#include "Enemies/Types/EnemyCentaurAct.h"
#include "EnemyCentaur.generated.h"

class UEnemyTelegraphComponent;

/** Where the bucket is (BossCentaur R6). */
UENUM(BlueprintType)
enum class EEnemyCentaurBucket : uint8
{
	/** In front of it: covers the body and hides the tanks. */
	Guard,
	/** Swung over the head, about to come down: the body is open. */
	Overhead,
	/** On the floor: the body is open. */
	Floor,
};

UCLASS()
class TYPICALSHOOTER_API AEnemyCentaur : public AEnemyCharacter, public IPlayerInteractive, public ICarriableHolder
{
	GENERATED_BODY()

public:
	AEnemyCentaur(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	/** Where the bucket is on the floor and over the head, from where the blueprint puts it (on guard). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Centaur")
	FVector BucketFloorOffset = FVector::ZeroVector;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Centaur")
	FVector BucketOverheadOffset = FVector::ZeroVector;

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

	/** Every machine: a stun began or ended. bInstant: it began before the centaur appeared here. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Centaur")
	void OnStunChanged(bool bStunned, bool bInstant);

	/** The bucket in its hands: a shield, on guard it covers the body and hides the tanks from the front (R5, R5a). */
	UFUNCTION(BlueprintPure, Category = "Centaur")
	class UEnemyBodyPartComponent* GetBucket() const { return Bucket; }

	UFUNCTION(BlueprintPure, Category = "Centaur")
	EEnemyCentaurBucket GetBucketPosition() const { return BucketPosition; }

	/** Server: move the bucket (R6). Returns whether it moved; the dead do not move it. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Centaur")
	bool MoveBucket(EEnemyCentaurBucket Position);

	/** Every machine: the bucket moved. bInstant: it was there before the centaur appeared here. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Centaur")
	void OnBucketMoved(EEnemyCentaurBucket Position, bool bInstant);

	/** What part of an attack it is at, for its animation. */
	UFUNCTION(BlueprintPure, Category = "Centaur")
	EEnemyCentaurAct GetAct() const { return ActState.Act; }

	/** How long the act lasts, s; 0: until the next one. */
	UFUNCTION(BlueprintPure, Category = "Centaur")
	float GetActDuration() const { return ActState.Duration; }

	/** Server: the attack goes on to Act; None when it is over. */
	void SetAct(EEnemyCentaurAct Act, float Duration = 0.f);

	/** What it does harder as its health falls (R18-R21). */
	UFUNCTION(BlueprintPure, Category = "Centaur")
	class UEnemyPhasesComponent* GetPhases() const { return Phases; }

	/** Every machine: a phase began, 0 = the first. bInstant: before the centaur appeared here. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Centaur")
	void OnPhaseChanged(int32 Phase, bool bInstant);

	/** Beaten, it gives up the NeoPlasma cores of the whole tank next to the player one by one and takes them back (NeoPlasma R13, R16). */
	virtual bool Offers(const AActor& Taker) const override;
	virtual bool Accepts(const AActor& Thing, const AActor& Carrier) const override;
	virtual AActor* TakeOut(const AActor& Taker) override;
	virtual void PutIn(AActor& Thing, const AActor& Carrier) override;
	virtual EInteractionType GetInteractionType_Implementation() const override { return EInteractionType::PickUp; }
	/** The player's hands take the core or put it in (UHandsComponent). */
	virtual void Interact_Implementation(EInteractionType InteractionType) override {}
	virtual FText GetInteractionName_Implementation() const override;

	UEnemyTelegraphComponent* GetTelegraph() const { return Telegraph; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

#if WITH_EDITOR
	/** Damage does not stagger it, it does not retreat or hide, its bucket goes down, a stun lasts. */
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif

	virtual void PostInitializeComponents() override;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void OnRep_BucketPosition();

	void PlaceBucket() const;
	void HandleStaggered(const FGameplayTag Tag, int32 Count);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Centaur", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UEnemyBodyPartComponent> Bucket;

	/** The signs of its attacks. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Centaur", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UEnemyTelegraphComponent> Telegraph;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Centaur", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UEnemyPhasesComponent> Phases;

	/** Its health bar in everybody's HUD (R27). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Centaur", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UEnemyBossBarComponent> BossBar;

	UPROPERTY(ReplicatedUsing = OnRep_BucketPosition)
	EEnemyCentaurBucket BucketPosition = EEnemyCentaurBucket::Guard;

	UPROPERTY(Replicated)
	FEnemyCentaurActState ActState;
};
