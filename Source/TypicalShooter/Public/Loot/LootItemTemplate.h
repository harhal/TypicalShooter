// Loot item template: describes a kind of item whose parameters are rolled by LootGenerator (LootGeneration R1).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ItemFragment.h"
#include "Items/ItemDefinition.h"
#include "Loot/LootPowerParams.h"
#include "Hex/HexFaces.h"
#include "PowerGrid/PowerGridFragment.h"
#include "StructUtils/InstancedStruct.h"
#include "LootItemTemplate.generated.h"

class ULootModifier;
class ULootRarity;
class UTexture2D;

/** One possible arrangement of open faces, picked by weight. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLootFaceShape
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (Bitmask, BitmaskEnum = "/Script/TypicalShooter.EHexFace"))
	int32 OpenFaces = HexFaces::AllFaces;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (ClampMin = 0))
	float Weight = 1.f;
};

/** A modifier the template can get, with its pick weight. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLootModifierEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	TObjectPtr<const ULootModifier> Modifier = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (ClampMin = 0))
	float Weight = 1.f;
};

/** A curse a receiver template can roll, with its pick weight (receiver abilities R20). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLootCurseOption
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (ExcludeBaseStruct))
	TInstancedStruct<FReceiverCurse> Curse;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (ClampMin = 0))
	float Weight = 1.f;
};

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULootItemTemplate : public UItemDefinition
{
	GENERATED_BODY()

public:
	/** Role in the power grid; never random. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Power Grid")
	EPowerItemType ItemType = EPowerItemType::Connector;

	/** Open face masks to pick from by weight; empty = all faces open. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Power Grid")
	TArray<FLootFaceShape> FaceShapes;

	/** Rotate the picked shape by a random multiple of 60 degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Power Grid")
	bool bRandomRotation = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Power Grid", meta = (EditCondition = "ItemType == EPowerItemType::Source", EditConditionHides))
	FLootSourceParams Source;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Power Grid", meta = (EditCondition = "ItemType == EPowerItemType::Receiver", EditConditionHides))
	FLootReceiverParams Receiver;

	/** Chance that a rolled receiver is cursed (receiver abilities R20). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Curse", meta = (ClampMin = 0, ClampMax = 1, EditCondition = "ItemType == EPowerItemType::Receiver", EditConditionHides))
	float CurseChance = 0.f;

	/** Curses to pick from by weight; those not allowed for the receiver type are skipped (R23). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Curse", meta = (EditCondition = "ItemType == EPowerItemType::Receiver", EditConditionHides))
	TArray<FLootCurseOption> Curses;

	/** Modifiers the rarity slots pick from. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Modifiers")
	TArray<FLootModifierEntry> ModifierPool;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text")
	FText DisplayName;

	/** Placeholders: {Power}, {Capacity}, {RefillTime}, {RequiredPower}, {MagazineSize}, {ReloadTime}, {Level}, {Rarity}.
	 *  Description lines of the picked modifiers follow on separate lines. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text", meta = (MultiLine = true))
	FText DescriptionFormat;

	/** Icon drawn in the cell centre for items of a rarity. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text")
	TMap<TObjectPtr<const ULootRarity>, TObjectPtr<UTexture2D>> IconsByRarity;

	/** Icon when there is no rarity or it is not in IconsByRarity. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text")
	TObjectPtr<UTexture2D> DefaultIcon = nullptr;

	/** Copied into every generated item as is (don't put an info fragment here: it is generated). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (ExcludeBaseStruct))
	TArray<TInstancedStruct<FItemFragment>> FixedFragments;

#if WITH_EDITOR
	/** A receiver without the numbers its type works with is an error. */
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
};
