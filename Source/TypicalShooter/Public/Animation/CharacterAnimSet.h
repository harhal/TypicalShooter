// Animations of one character type (Docs/Features/Locomotion.md, "Тип персонажа"): montages of the one-shot actions
// per view. The player and every enemy type point at their own set; a new enemy type = a new set.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "CharacterAnimSet.generated.h"

class UAnimMontage;
class USkeletalMesh;

/** Which mesh a montage is for: the full body everyone else sees, or the owner's first person arms. */
UENUM(BlueprintType)
enum class ECharacterView : uint8
{
	ThirdPerson,
	FirstPerson,
};

UCLASS(BlueprintType)
class TYPICALSHOOTER_API UCharacterAnimSet : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Action tag → montage on the full body (slots UpperBody / Additive / FullBody of the base ABP). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions", meta = (Categories = "Action"))
	TMap<FGameplayTag, TObjectPtr<UAnimMontage>> ThirdPersonActions;

	/** Action tag → montage on the first person arms (player only). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions", meta = (Categories = "Action"))
	TMap<FGameplayTag, TObjectPtr<UAnimMontage>> FirstPersonActions;

	/** Weapon mesh shown in the hands of this stance (none = empty hands). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<USkeletalMesh> HeldWeaponMesh;

	/** Socket of the character's meshes the held weapon is attached to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FName HeldWeaponSocket = TEXT("HandGrip_R");

	/** Montage of Action for View, or null when the set has none. */
	UAnimMontage* FindMontage(FGameplayTag Action, ECharacterView View) const;
};
