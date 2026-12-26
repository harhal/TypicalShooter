// What the buffer's body tells its animation blueprint on every machine (Docs/Features/BufferBody.md R7, R10): the hits it
// takes, what it reacts to (its link broke, it is staggered, it died) and whether its link holds. Which clip that is and how
// a hit rocks the chair is the blueprint's business. It also keeps the body's parts on the bones of its mesh and lights the
// screens while the link holds (R2, R8).

#pragma once

#include "Enemies/Types/BufferBodyReaction.h"
#include "Enemies/Types/EnemyBodyHitsComponent.h"
#include "BufferBodyComponent.generated.h"

class UEnemyTelegraphComponent;
class USkeletalMeshComponent;

/** bInstant: the body just appeared here with this reaction, show it so without playing how it got there. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FBufferBodyReactionChanged, EBufferBodyReaction, NewReaction, bool, bInstant);

UCLASS(ClassGroup = (Enemies))
class TYPICALSHOOTER_API UBufferBodyComponent : public UEnemyBodyHitsComponent
{
	GENERATED_BODY()

public:
	UBufferBodyComponent();

	/** Every machine. */
	UPROPERTY(BlueprintAssignable, Category = "Body")
	FBufferBodyReactionChanged OnReactionChanged;

	/** Parts of the body with this component tag show only while the link holds (the holographic screens). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body")
	FName LinkPartsTag;

	/** Server: what the body reacts to now. */
	void SetReaction(EBufferBodyReaction NewReaction);

	UFUNCTION(BlueprintPure, Category = "Body")
	EBufferBodyReaction GetReaction() const { return Reaction; }

	/** Every machine. */
	UFUNCTION(BlueprintPure, Category = "Body")
	bool IsLinked() const;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void OnRep_Reaction();

	/** The body's other parts take the bones of its mesh. */
	void GatherParts();
	void UpdateLinkParts() const;

	UPROPERTY(ReplicatedUsing = OnRep_Reaction)
	EBufferBodyReaction Reaction = EBufferBodyReaction::None;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USkeletalMeshComponent>> LinkParts;

	UPROPERTY(Transient)
	TObjectPtr<UEnemyTelegraphComponent> Telegraph;
};
