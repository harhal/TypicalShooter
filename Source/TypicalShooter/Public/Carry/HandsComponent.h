// The hands of a player (NeoPlasma R5-R8): carry one thing at a time in front of the pawn, seen by everybody. While they are full,
// abilities that need them are blocked (CarryTags::State_HandsFull). The server decides; what is carried is attached to the pawn.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HandsComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHandsChangedDelegate, AActor*, Carried);

UCLASS(ClassGroup = (Interaction), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UHandsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHandsComponent();

	/** Where the thing is held, from the middle of the pawn. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hands", meta = (Units = "cm"))
	FVector HoldOffset = FVector::ZeroVector;

	/** The floor to put it on is looked for this far down; without a floor it falls. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hands", meta = (ClampMin = "0", Units = "cm"))
	float FloorProbe = 0.f;

	/** Every machine: what is carried now, null = nothing. */
	UPROPERTY(BlueprintAssignable, Category = "Hands")
	FHandsChangedDelegate OnHandsChanged;

	UFUNCTION(BlueprintPure, Category = "Hands")
	AActor* GetCarried() const { return Carried; }
	bool IsFull() const { return Carried != nullptr; }

	/** Server: takes Thing (an ICarriable) if the hands are empty and nobody carries it. */
	bool Take(AActor* Thing);

	/** Server: puts it on the floor in front, not through a wall. */
	void PutDown();

	/** Server: lets go of it where it is; it flies on with the pawn's speed. */
	void Drop();

	/** Every machine: E does something to Target now. Full hands only put what they carry into an ICarriableHolder, empty ones want something in it. */
	static bool CanUse(const AActor* Pawn, const AActor* Target);

	/** Server: Pawn's hands take Target or one thing out of it, or put into it what they carry (ICarriableHolder); anything else is left alone. */
	static void UseOn(const AActor* Pawn, AActor* Target);

	/** Asks the server to put down what Pawn carries; false = the hands are empty (the key does its usual work). */
	static bool RequestPutDown(const AActor* Pawn);

	/** Hands of Pawn, null if it has none. */
	static UHandsComponent* Find(const AActor* Pawn);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif

protected:
	virtual void EndPlay(EEndPlayReason::Type Reason) override;

private:
	UFUNCTION(Server, Reliable)
	void ServerPutDown();

	UFUNCTION()
	void OnRep_Carried() { ApplyCarried(); }

	UFUNCTION()
	void HandleCarriedDestroyed(AActor* Destroyed);

	/** Server: on its own again at Place; returns it. */
	AActor* Release(const FVector& Place);
	FVector FindPlaceInFront() const;
	void SetCarried(AActor* Thing);
	/** Every machine: the tag, abilities that need the hands stop, the event. */
	void ApplyCarried();

	UPROPERTY(ReplicatedUsing = OnRep_Carried)
	TObjectPtr<AActor> Carried;

	bool bTagged = false;
};
