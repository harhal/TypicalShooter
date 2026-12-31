// Where the character's inventory has its slots and which cells belong to which slot's area (ItemUpgrades R1, R27).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "HhAxialCoord.h"
#include "ItemBuild/ItemBuildSolver.h"
#include "InventorySlotLayout.generated.h"

class UItemDefinition;

/** A number the slot itself gives the item working in it: the base power (ItemUpgrades R46). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FInventorySlotSupply
{
	GENERATED_BODY()

	/** Empty = the slot gives nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Supply", meta = (Categories = "Item.Property"))
	FGameplayTag Property;

	/** The value from the start, then after every upgrade of the slot in the meta progress. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Supply")
	TArray<float> Levels;

	int32 GetMaxLevel() const { return FMath::Max(0, Levels.Num() - 1); }
	/** A level over the last one counts as the last one. */
	FItemSupply Get(int32 Level) const;
};

/** A cell where an item of the slot's role works. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FInventorySlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slot")
	FHhAxialCoord Location;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slot", meta = (Categories = "Item.Role"))
	FGameplayTag Role;

	/** Works in the slot while no item of its role lies there; takes no cell (ItemUpgrades R2a). Null = nothing does. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slot")
	TObjectPtr<const UItemDefinition> BuiltInItem;

	/** The slot's area is open from the start of a run, without any progress (ItemUpgrades R27). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slot")
	bool bOpenAtStart = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slot")
	FInventorySlotSupply Supply;
};

UCLASS(BlueprintType)
class TYPICALSHOOTER_API UInventorySlotLayout : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Radius of the whole inventory, with every area open. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout", meta = (ClampMin = 0))
	int32 Radius = 0;

	/** An area is named by the index of its slot: new slots go to the end, saved progress remembers the indices. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout", meta = (TitleProperty = "Role"))
	TArray<FInventorySlot> Slots;

	/** Null for an ordinary cell. */
	const FInventorySlot* FindSlot(const FHhAxialCoord& Location) const;
	/** Index of the slot whose area the cell is in: the nearest one; of several, the one nearest to the centre, then the
	 *  clockwise one. INDEX_NONE outside the inventory. */
	int32 GetArea(const FHhAxialCoord& Location) const;
	/** Areas open from the start of a run. */
	TArray<int32> GetStartingAreas() const;
	/** Roles of the slots none of which is in OpenAreas. */
	FGameplayTagContainer GetClosedRoles(TConstArrayView<int32> OpenAreas) const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
};
