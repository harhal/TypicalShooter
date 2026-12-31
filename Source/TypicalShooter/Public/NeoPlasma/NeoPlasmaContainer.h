// A container of NeoPlasma in a level (NeoPlasma R14-R16): a player takes the cores out of it by hand and puts them in. Shots that
// hit it set off everything in it at once; blasts from outside and an empty one do nothing. How it looks and opens: its blueprint.

#pragma once

#include "CoreMinimal.h"
#include "Carry/CarriableHolder.h"
#include "GameFramework/Actor.h"
#include "InteractionComponent.h"
#include "NeoPlasma/NeoPlasmaBattery.h"
#include "NeoPlasmaContainer.generated.h"

class UNeoPlasmaTriggerComponent;
class USphereComponent;

UCLASS()
class TYPICALSHOOTER_API ANeoPlasmaContainer : public AActor, public IPlayerInteractive, public ICarriableHolder
{
	GENERATED_BODY()

public:
	ANeoPlasmaContainer();

	/** Cores: set for each one in the level. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, ReplicatedUsing = OnRep_Battery, Category = "NeoPlasma")
	FNeoPlasmaBattery Battery;

	/** Damage of shots it stands with cores in it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NeoPlasma", meta = (ClampMin = "0"))
	float Durability = 0.f;

	/** Every machine: so many cores are in it. bInstant: nobody saw it happen, show only the result. */
	UFUNCTION(BlueprintImplementableEvent, Category = "NeoPlasma")
	void OnCoresChanged(int32 CoresLeft, bool bInstant);

	/** Every machine: it went off, only the frame is left. */
	UFUNCTION(BlueprintImplementableEvent, Category = "NeoPlasma")
	void OnExploded(bool bInstant);

	UFUNCTION(BlueprintPure, Category = "NeoPlasma")
	int32 GetCoresLeft() const { return Battery.GetCoresLeft(); }

	virtual EInteractionType GetInteractionType_Implementation() const override { return EInteractionType::PickUp; }
	/** The player's hands take a core out or put it in (UHandsComponent). */
	virtual void Interact_Implementation(EInteractionType InteractionType) override {}
	virtual FText GetInteractionName_Implementation() const override { return Battery.GetCoreName(); }

	virtual bool Offers(const AActor& Taker) const override { return Battery.HasCores(); }
	virtual bool Accepts(const AActor& Thing, const AActor& Carrier) const override { return Battery.Accepts(Thing); }
	virtual AActor* TakeOut(const AActor& Taker) override;
	virtual void PutIn(AActor& Thing, const AActor& Carrier) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif

protected:
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;

private:
	void HandleHit(AActor* Source, float Damage, bool bByBlast);

	UFUNCTION()
	void OnRep_Battery();

	/** Server: the battery changed. */
	void Changed();
	void Show(bool bInstant);

	UPROPERTY(VisibleAnywhere, Category = "NeoPlasma")
	TObjectPtr<UNeoPlasmaTriggerComponent> Trigger;

	/** Reach of the interaction (PlayerInteraction channel). */
	UPROPERTY(VisibleAnywhere, Category = "NeoPlasma")
	TObjectPtr<USphereComponent> InteractionSphere;

	float DamageTaken = 0.f;
	/** A client: the server has told what is inside; what comes later happens before its eyes. */
	bool bTold = false;
};
