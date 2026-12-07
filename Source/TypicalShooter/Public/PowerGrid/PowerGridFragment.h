// Item fragment: the item's role in the inventory power grid - type, open faces, source / receiver parameters (R1-R3).

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "ItemFragment.h"
#include "PowerGrid/HexFaces.h"
#include "Abilities/GameplayAbility.h"
#include "PowerGrid/ReceiverSlots.h"
#include "Grenade/GrenadeTypes.h"
#include "Shield/ShieldTypes.h"
#include "Shooting/ShotModifier.h"
#include "PowerGridFragment.generated.h"

/** Role of an item in the power grid (R1). */
UENUM(BlueprintType)
enum class EPowerItemType : uint8
{
	/** Gives its power to every open face; accepts nothing (R7, R8). */
	Source,
	/** Grants its ability when powered in a receiver slot; passes nothing on (R2b, R5, R6). */
	Receiver,
	/** Passes power through any open face in both directions (R2b, R10). */
	Connector,
};

/** What an emptied source takes to refill its charges (power sources R4). */
UENUM(BlueprintType)
enum class EPowerSourceRefill : uint8
{
	/** Never refills. */
	None,
	/** Pain converter: a share of the holder's max health (R4a). */
	Pain,
	/** Energy converter: charged batteries from the holder's inventory, left discharged (R4b). */
	Battery,
	/** Soul converter: souls from the holder's inventory, destroyed (R4c). */
	Soul,
};

/** Parameters used when the item is a source (power grid R7; power sources R1-R4). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FPowerSourceParams
{
	GENERATED_BODY()

	/** Power given to each open face while the source works. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power Source", meta = (ClampMin = 0))
	int32 Power = 1;

	/** Charges of a full source; it works while it has any (R2). 0 = no charges, always works (tests, placeholders). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power Source", meta = (ClampMin = 0))
	int32 Capacity = 0;

	/** Resource an emptied source takes to refill (R3, R4). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power Source")
	EPowerSourceRefill Refill = EPowerSourceRefill::None;

	/** Time an emptied source stays off while refilling, seconds (R3). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power Source", meta = (ClampMin = 0, Units = "s"))
	float RefillTime = 2.f;

	/** Pain converter: percent of the holder's max health taken per refill (R4a). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power Source", meta = (ClampMin = 0, ClampMax = 100,
		EditCondition = "Refill == EPowerSourceRefill::Pain", EditConditionHides))
	float HealthCostPercent = 10.f;

	/** Energy / soul converter: batteries or souls taken per refill (R4b, R4c). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power Source", meta = (ClampMin = 1,
		EditCondition = "Refill == EPowerSourceRefill::Battery || Refill == EPowerSourceRefill::Soul", EditConditionHides))
	int32 ItemsPerRefill = 1;

	bool UsesCharge() const { return Capacity > 0; }
};

/** Parameters used when the item is a receiver (R5, R6). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FPowerReceiverParams
{
	GENERATED_BODY()

	/** Receiver type: the only slot the receiver works in; elsewhere it is just stored (receiver abilities R1, R2). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power Receiver")
	EReceiverSlot Type = EReceiverSlot::Weapon;

	/** Ability granted while the receiver is powered in its slot. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power Receiver")
	TSubclassOf<UGameplayAbility> Ability;

	/** Minimal incoming power for the ability to work. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power Receiver", meta = (ClampMin = 0))
	int32 RequiredPower = 1;

	/** Base parameters of the ability ("the barrel"): while the receiver works in a slot they are the base values of
	 *  that slot's attack attributes; unset parameters keep the neutral defaults (R5a). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power Receiver")
	TArray<FAttackStatBonus> BaseStats;

	/** Weapon: rounds of a full magazine, its stored charge (power sources R7, R10). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power Receiver", meta = (ClampMin = 1, EditCondition = "Type == EReceiverSlot::Weapon", EditConditionHides))
	int32 MagazineSize = 12;

	/** Weapon: time from paying for a magazine to having it loaded, seconds (power sources R10). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power Receiver", meta = (ClampMin = 0, Units = "s", EditCondition = "Type == EReceiverSlot::Weapon", EditConditionHides))
	float ReloadTime = 1.5f;

	/** Base of a grenade receiver (receiver abilities R13-R16). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power Receiver", meta = (EditCondition = "Type == EReceiverSlot::Grenade", EditConditionHides))
	FGrenadeParams Grenade;

	/** Base of a shield receiver (receiver abilities R17, R18). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power Receiver", meta = (EditCondition = "Type == EReceiverSlot::Shield", EditConditionHides))
	FShieldParams Shield;

	/** At most one curse, kept whatever the stats (receiver abilities R20); empty = not cursed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power Receiver", meta = (ExcludeBaseStruct))
	TInstancedStruct<FReceiverCurse> Curse;

	/** Receiver parameters of the item granting an ability (its spec's source object); null if it is no power item. */
	static const FPowerReceiverParams* Find(const UObject* ReceiverItem);
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FPowerGrid_ItemFragment : public FItemFragment
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Fragment")
	EPowerItemType ItemType = EPowerItemType::Connector;

	/** Open faces of the unrotated item (bit per EHexFace). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Fragment", meta = (Bitmask, BitmaskEnum = "/Script/TypicalShooter.EHexFace"))
	int32 OpenFaces = HexFaces::AllFaces;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Fragment", meta = (EditCondition = "ItemType == EPowerItemType::Source", EditConditionHides))
	FPowerSourceParams Source;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Fragment", meta = (EditCondition = "ItemType == EPowerItemType::Receiver", EditConditionHides))
	FPowerReceiverParams Receiver;

	/** Open faces after Rotation clockwise 60-degree steps (R3). */
	int32 GetOpenFaces(const int32 Rotation) const { return HexFaces::RotateMask(OpenFaces, Rotation); }
	bool IsFaceOpen(const EHexFace Face, const int32 Rotation) const { return HexFaces::IsOpen(GetOpenFaces(Rotation), Face); }
};
