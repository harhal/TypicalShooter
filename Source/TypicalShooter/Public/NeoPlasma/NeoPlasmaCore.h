// A core of NeoPlasma on its own (NeoPlasma R3, R4, R8): a glowing ball that rolls about, pushed by whoever walks into it, and lies
// until the level ends. A shot sets it off at once, a blast near it a moment later, so cores on the floor set off each other.
// A player takes it into the hands (R5); there nothing sets it off (R7).

#pragma once

#include "CoreMinimal.h"
#include "Carry/Carriable.h"
#include "GameFramework/Actor.h"
#include "InteractionComponent.h"
#include "NeoPlasma/NeoPlasmaBlast.h"
#include "NeoPlasmaCore.generated.h"

class UNeoPlasmaTriggerComponent;
class USphereComponent;
class UStaticMeshComponent;

UCLASS()
class TYPICALSHOOTER_API ANeoPlasmaCore : public AActor, public IPlayerInteractive, public ICarriable
{
	GENERATED_BODY()

public:
	ANeoPlasmaCore();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NeoPlasma")
	FNeoPlasmaBlast Blast;

	/** From a blast that reached it to its own. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NeoPlasma", meta = (ClampMin = "0", Units = "s"))
	float ChainDelay = 0.f;

	/** In the interaction list. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NeoPlasma")
	FText DisplayName;

	virtual EInteractionType GetInteractionType_Implementation() const override { return EInteractionType::PickUp; }
	/** The player's hands take it (UHandsComponent). */
	virtual void Interact_Implementation(EInteractionType InteractionType) override {}
	virtual FText GetInteractionName_Implementation() const override { return DisplayName; }
	virtual void SetCarried(bool bInCarried) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server: a core of Class comes loose at Place with Velocity; DamageScale: of the level of whoever had it. */
	static ANeoPlasmaCore* Drop(UWorld& World, TSubclassOf<ANeoPlasmaCore> Class, const FTransform& Place, const FVector& Velocity, float DamageScale);

	/** Server: goes off now, once. Source is credited with the damage. */
	void Explode(AActor* Source);

	/** Every machine: it went off, before it is gone. */
	UFUNCTION(BlueprintImplementableEvent, Category = "NeoPlasma")
	void OnExploded();

	UFUNCTION(BlueprintPure, Category = "NeoPlasma")
	UStaticMeshComponent* GetBall() const { return Ball; }

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif

protected:
	virtual void BeginPlay() override;

private:
	void HandleHit(AActor* Source, float Damage, bool bByBlast);

	/** Every machine: a body of its own only while nobody carries it. */
	UFUNCTION()
	void ApplyCarried();

	UFUNCTION(NetMulticast, Reliable)
	void MulticastExploded();

	UPROPERTY(VisibleAnywhere, Category = "NeoPlasma")
	TObjectPtr<UStaticMeshComponent> Ball;

	/** Reach of the interaction (PlayerInteraction channel). */
	UPROPERTY(VisibleAnywhere, Category = "NeoPlasma")
	TObjectPtr<USphereComponent> InteractionSphere;

	UPROPERTY(VisibleAnywhere, Category = "NeoPlasma")
	TObjectPtr<UNeoPlasmaTriggerComponent> Trigger;

	UPROPERTY(ReplicatedUsing = ApplyCarried)
	bool bCarried = false;

	FTimerHandle ChainTimer;
	float Scale = 1.f;
	bool bExploded = false;
};
