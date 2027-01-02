// What an office worker looks like (OfficeWorkers R6): the parts by their names in the kit and the places in its palettes.
// A plain value: the server picks it, every machine dresses the worker by it.

#pragma once

#include "CoreMinimal.h"
#include "Misc/EnumRange.h"
#include "OfficeWorkerLook.generated.h"

/** A place for one part of a worker. */
UENUM(BlueprintType)
enum class EOfficeWorkerSlot : uint8
{
	Body,
	Hair,
	Beard,
	Glasses,
	Accessory,
	/** Where the tie parasite attaches; everybody has one (R20). */
	NeckImplant,
	/** The temple or the skull. */
	HeadImplant,
	EyeImplant,
	JawImplant,
	ArmImplant,
	LegImplant
};
ENUM_RANGE_BY_FIRST_AND_LAST(EOfficeWorkerSlot, EOfficeWorkerSlot::Body, EOfficeWorkerSlot::LegImplant);

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FOfficeWorkerLook
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Look")
	FName Body;

	/** None = without this part; the same for the parts below. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Look")
	FName Hair;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Look")
	FName Beard;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Look")
	FName Glasses;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Look")
	FName Accessory;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Look")
	FName NeckImplant;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Look")
	FName HeadImplant;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Look")
	FName EyeImplant;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Look")
	FName JawImplant;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Look")
	FName ArmImplant;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Look")
	FName LegImplant;

	/** Places in the palettes of the body's complexion. The beard and the brows have the colour of the hair (R9). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Look")
	int32 HairColor = INDEX_NONE;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Look")
	int32 SkinTone = INDEX_NONE;

	/** A place in the clothes of the kit. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Look")
	int32 Clothes = INDEX_NONE;

	FName GetPart(EOfficeWorkerSlot Slot) const;
	void SetPart(EOfficeWorkerSlot Slot, FName Part);

	/** False until a look has been picked. */
	bool IsPicked() const { return !Body.IsNone(); }

	bool operator==(const FOfficeWorkerLook& Other) const = default;
};
