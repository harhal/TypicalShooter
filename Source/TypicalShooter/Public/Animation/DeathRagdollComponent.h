// Death ragdoll of a character (Docs/Features/Locomotion.md, R20): remembers the last hit taken through the owner's
// UGasDamageReceiverComponent and, when the owner's UHealthComponent is depleted (server), turns the body mesh
// (ACharacter::GetMesh) into a ragdoll pushed along that hit. Replicated: clients start the same ragdoll.
// Requires a physics asset on the mesh. How long the body stays is the owner's business (enemy DeathLifeSpan).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DeathRagdollComponent.generated.h"

struct FHitResult;
struct FShotDamage;

USTRUCT()
struct FDeathRagdollState
{
	GENERATED_BODY()

	UPROPERTY()
	bool bActive = false;

	/** Velocity change applied to every body, cm/s. */
	UPROPERTY()
	FVector_NetQuantize10 Impulse = FVector::ZeroVector;
};

UCLASS(ClassGroup = (Animation), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UDeathRagdollComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDeathRagdollComponent();

	/** Off for a body whose physics asset is unusable or that plays its own death clip (the cyber dog). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ragdoll")
	bool bRagdollOnDeath = true;

	/** Speed the killing hit adds to the body, cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ragdoll", meta = (ClampMin = 0))
	float ImpulseSpeed = 400.f;

	/** Collision profile of the body mesh while it is a ragdoll. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ragdoll")
	FName RagdollProfile = TEXT("Ragdoll");

	UFUNCTION(BlueprintPure, Category = "Ragdoll")
	bool IsRagdolling() const { return State.bActive; }

	/** Velocity change of the ragdoll's push, cm/s. */
	FVector GetImpulse() const { return State.Impulse; }

	/** Server: turns the body into a ragdoll pushed along the last hit (also called on health depletion). */
	void StartRagdoll();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

private:
	void OnDamageReceived(const FShotDamage& Damage, const FHitResult& Hit);

	UFUNCTION()
	void OnRep_State();

	/** Switches the body mesh to physics and pushes it (every machine). */
	void ApplyRagdoll();

	UPROPERTY(ReplicatedUsing = OnRep_State)
	FDeathRagdollState State;

	FVector LastPushDirection = FVector::ZeroVector;
	bool bApplied = false;
};
