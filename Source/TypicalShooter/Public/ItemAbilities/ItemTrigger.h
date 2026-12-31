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
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Trigger_Kill);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Trigger_Explosion);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Trigger_Limit);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Trigger_Flight);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Trigger_Shot);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Trigger_Overheat);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Trigger_Absorbed);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Trigger_Dodge_Collision);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Trigger_Dodge_Pass);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Trigger_Heat_Jammed);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Trigger_Heat_Cold);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Trigger_Shield_Block);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Trigger_Jump_Ground);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Trigger_Jump_Air);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Trigger_Jump_Landing);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Trigger_Dodge_Start);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Trigger_Dodge_End);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Trigger_Reborn);
}

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FItemTrigger
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Trigger", meta = (Categories = "Item.Trigger"))
	FGameplayTag Kind;

	/** Of a hit: the centre of the projectile, outside of what it hit; of its limit and its flight: the projectile. Of an explosion: its centre.
	 *  Of a kill: whoever died. Of a shot: the point it starts from. Of a dodge into or through an enemy: the point of the collision, or the
	 *  point of the path nearest to the enemy. Of everything else: the owner. */
	UPROPERTY(BlueprintReadOnly, Category = "Trigger")
	FVector Location = FVector::ZeroVector;

	/** Away from the surface; zero if there is none. */
	UPROPERTY(BlueprintReadOnly, Category = "Trigger")
	FVector Normal = FVector::ZeroVector;

	/** Where the shot or the dodge was going; of a kill by an explosion: away from its centre; of a stopped hit: to whoever shot; of everything else: where the
	 *  owner aims. */
	UPROPERTY(BlueprintReadOnly, Category = "Trigger")
	FVector Direction = FVector::ZeroVector;

	/** Who was hit, killed or passed, or whose hit was stopped; null for the world. */
	UPROPERTY(BlueprintReadOnly, Category = "Trigger")
	TObjectPtr<AActor> Target;

	/** Of a shot, its hit, limit or kill: the damage of a projectile; of an explosion and its kills: the damage at its centre; of a flight:
	 *  the seconds; of an overheat: the heat lost at once; of an absorbed item: 1; of a stopped hit:
	 *  the damage stopped; of a landing: the speed of the fall; of a rebirth: the health. 0 of everything else. */
	UPROPERTY(BlueprintReadOnly, Category = "Trigger")
	float Amount = 0.f;
};
