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
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Trigger_Overheat);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Trigger_Absorbed);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Trigger_Dodge_Collision);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Trigger_Dodge_Pass);
}

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FItemTrigger
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Trigger", meta = (Categories = "Item.Trigger"))
	FGameplayTag Kind;

	/** Of a hit: the centre of the projectile, outside of what it hit. Of an overheat or an absorbed item: the owner.
	 *  Of a dodge: the point of the collision, or the point of its path nearest to the enemy it passes. */
	UPROPERTY(BlueprintReadOnly, Category = "Trigger")
	FVector Location = FVector::ZeroVector;

	/** Away from the surface; zero if there is none. */
	UPROPERTY(BlueprintReadOnly, Category = "Trigger")
	FVector Normal = FVector::ZeroVector;

	/** Where the shot or the dodge was going; of an overheat or an absorbed item: where the owner aims. */
	UPROPERTY(BlueprintReadOnly, Category = "Trigger")
	FVector Direction = FVector::ZeroVector;

	/** Who was hit or passed; null for the world. */
	UPROPERTY(BlueprintReadOnly, Category = "Trigger")
	TObjectPtr<AActor> Target;

	/** Of a hit: the damage of the shot; of an overheat: the heat lost at once; of an absorbed item: 1; of a dodge: 0. */
	UPROPERTY(BlueprintReadOnly, Category = "Trigger")
	float Amount = 0.f;
};
