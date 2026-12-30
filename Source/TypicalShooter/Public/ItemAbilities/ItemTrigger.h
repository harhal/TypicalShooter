// Something that happened to an item's ability and may set another one off (ItemUpgrades R42): a shot hit, exploded... Every trigger
// comes to the ability as one event; what to do about it is up to the ability.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "NativeGameplayTags.h"
#include "ItemTrigger.generated.h"

namespace ItemTriggerTags
{
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Trigger);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Trigger_Hit_Target);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Trigger_Hit_World);
}

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FItemTrigger
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Trigger", meta = (Categories = "Item.Trigger"))
	FGameplayTag Kind;

	/** Of a hit: the centre of the projectile, outside of what it hit. */
	UPROPERTY(BlueprintReadOnly, Category = "Trigger")
	FVector Location = FVector::ZeroVector;

	/** Away from the surface; zero if there is none. */
	UPROPERTY(BlueprintReadOnly, Category = "Trigger")
	FVector Normal = FVector::ZeroVector;

	/** Where the shot was going. */
	UPROPERTY(BlueprintReadOnly, Category = "Trigger")
	FVector Direction = FVector::ZeroVector;

	/** Who was hit; null for the world. */
	UPROPERTY(BlueprintReadOnly, Category = "Trigger")
	TObjectPtr<AActor> Target;

	/** Of a hit: the damage of the shot. */
	UPROPERTY(BlueprintReadOnly, Category = "Trigger")
	float Amount = 0.f;
};
