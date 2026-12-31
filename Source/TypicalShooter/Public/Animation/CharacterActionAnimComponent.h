// Plays one-shot actions (Action.* tags) on the owner's meshes from its UCharacterAnimSet: the full body mesh
// (ACharacter::GetMesh) and first person meshes (EFirstPersonPrimitiveType::FirstPerson). Cosmetic, replicated by an
// unreliable multicast. Docs/Features/Locomotion.md, "Разовые анимации".

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Animation/CharacterAnimSet.h"
#include "CharacterActionAnimComponent.generated.h"

class USkeletalMeshComponent;

DECLARE_MULTICAST_DELEGATE_OneParam(FCharacterActionPlayed, FGameplayTag);

UCLASS(ClassGroup = (Animation), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UCharacterActionAnimComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCharacterActionAnimComponent();

	/** This machine: the held weapon is seen or not (the hands carry something, NeoPlasma R5). */
	UFUNCTION(BlueprintCallable, Category = "Animation")
	void SetHeldWeaponShown(bool bShown);

	/** Montages of this character type. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UCharacterAnimSet> AnimSet;

	/** Server: plays Action on every machine (shots of server-side abilities). */
	UFUNCTION(BlueprintCallable, Category = "Animation")
	void PlayAction(FGameplayTag Action);

	/** Owning client: plays Action at once here, then on the others through the server (local actions: interaction). */
	UFUNCTION(BlueprintCallable, Category = "Animation")
	void PlayLocalAction(FGameplayTag Action);

	/** Server: loops Action on every machine until another one or none (an invalid tag) is set. Looped is the last section
	 *  of its montage. */
	void SetHeldAction(FGameplayTag Action);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Fires on each machine where an action is played, before its montages start. */
	FCharacterActionPlayed& GetActionPlayedDelegate() { return ActionPlayed; }

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION(Server, Unreliable)
	void ServerPlayAction(FGameplayTag Action);

	/** bSkipLocalOwner: the owning client already played it (PlayLocalAction). */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlayAction(FGameplayTag Action, bool bSkipLocalOwner);

	/** Attaches AnimSet's held weapon to the full body mesh and to the first person meshes; none in the lobby (empty
	 *  hands, GameLoop R2). */
	void AttachHeldWeapon();
	/** The weapon in the body's and in the arms' hand, on this machine. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<class USkeletalMeshComponent>> HeldWeapons;
	bool bHeldWeaponShown = true;
	void PlayActionHere(FGameplayTag Action);
	/** The body and the first person meshes. */
	void ForEachMesh(TFunctionRef<void(USkeletalMeshComponent&, ECharacterView)> Do) const;
	UAnimMontage* PlayOnMesh(USkeletalMeshComponent& Mesh, FGameplayTag Action, ECharacterView View) const;

	/** Stops the montages of Previous and starts the ones of HeldAction. */
	UFUNCTION()
	void OnRep_HeldAction(FGameplayTag Previous);

	UPROPERTY(ReplicatedUsing = OnRep_HeldAction)
	FGameplayTag HeldAction;

	bool IsLocallyControlledOwner() const;

	FCharacterActionPlayed ActionPlayed;
};
