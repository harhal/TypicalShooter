// Item fragment of what mechanisms run on (LevelRooms R12): batteries and souls.

#pragma once

#include "CoreMinimal.h"
#include "ItemFragment.h"
#include "PowerResourceFragment.generated.h"

class UInventoryComponent;
class UInventoryItem;

UENUM(BlueprintType)
enum class EPowerResourceKind : uint8
{
	Battery,
	Soul,
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FPowerResource_ItemFragment : public FItemFragment
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Fragment")
	EPowerResourceKind Kind = EPowerResourceKind::Battery;
};

namespace PowerResource
{
	/** Item is a resource of Kind. */
	TYPICALSHOOTER_API bool IsOfKind(const UInventoryItem* Item, EPowerResourceKind Kind);
	/** Items of Kind in Inventory. */
	TYPICALSHOOTER_API int32 Count(const UInventoryComponent& Inventory, EPowerResourceKind Kind);
}
