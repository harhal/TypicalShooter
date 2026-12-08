// Junk (LevelStructures R7): loot that is good for nothing but trade at a shop. Three kinds; one item = one unit.

#pragma once

#include "CoreMinimal.h"
#include "InventoryItemManifest.h"
#include "ItemFragment.h"
#include "JunkItems.generated.h"

class UInventoryItem;

UENUM(BlueprintType)
enum class EJunkKind : uint8
{
	Scrap,
	Sulfur,
	Gossip,
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FJunk_ItemFragment : public FItemFragment
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Fragment")
	EJunkKind Kind = EJunkKind::Scrap;
};

namespace JunkItems
{
	constexpr int32 KindCount = 3;

	/** A junk item of Kind: name, a description naming the kind, a pixel icon. */
	TYPICALSHOOTER_API FInventoryItemManifest Make(EJunkKind Kind);

	TYPICALSHOOTER_API FText GetKindName(EJunkKind Kind);

	/** The junk kind of Item; unset for anything else. */
	TYPICALSHOOTER_API TOptional<EJunkKind> GetKind(const UInventoryItem* Item);
}
