// Random power grid parameters of a loot template (LootGeneration R1, R2).

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Loot/LootRange.h"
#include "PowerGrid/PowerGridFragment.h"
#include "Shooting/AttackTypes.h"
#include "Stats/CharacterStatBonus.h"
#include "LootPowerParams.generated.h"

/** Attack attribute with a random value; rolls into FAttackStatBonus. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLootAttackStatRange
{
	GENERATED_BODY()

	FAttackStatBonus Roll(FRandomStream& Stream, float LevelMultiplier) const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	EAttackAttribute Attribute = EAttackAttribute::DamagePhysical;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	FLootFloatRange Value;
};

/** Character stat bonus with a random value; rolls into FCharacterStatBonus (receiver abilities R8). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLootStatRange
{
	GENERATED_BODY()

	FCharacterStatBonus Roll(FRandomStream& Stream, float LevelMultiplier) const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	ECharacterStat Stat = ECharacterStat::WeaponDamage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	FLootFloatRange Value;
};

/** Source parameters: ranges for the numbers, fixed refill kind (power sources R1, R4). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLootSourceParams
{
	GENERATED_BODY()

	FPowerSourceParams Roll(FRandomStream& Stream, float LevelMultiplier) const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	FLootIntRange Power = FLootIntRange(1, 1);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	FLootIntRange Capacity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	EPowerSourceRefill Refill = EPowerSourceRefill::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	FLootFloatRange RefillTime = FLootFloatRange(2.f, 2.f);

	/** Pain converter: percent of max health per refill (R4a). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (EditCondition = "Refill == EPowerSourceRefill::Pain", EditConditionHides))
	FLootFloatRange HealthCostPercent = FLootFloatRange(10.f, 10.f);

	/** Energy / soul converter: batteries or souls per refill (R4b, R4c). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (EditCondition = "Refill == EPowerSourceRefill::Battery || Refill == EPowerSourceRefill::Soul", EditConditionHides))
	FLootIntRange ItemsPerRefill = FLootIntRange(1, 1);
};

/** Receiver parameters: fixed ability, ranges for the numbers. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLootReceiverParams
{
	GENERATED_BODY()

	FPowerReceiverParams Roll(FRandomStream& Stream, float LevelMultiplier) const;

	/** Weapon / grenade / shield: the slot it works in (receiver abilities R1); never random. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	EReceiverSlot Type = EReceiverSlot::Weapon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	TSubclassOf<UGameplayAbility> Ability;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	FLootIntRange RequiredPower = FLootIntRange(1, 1);

	/** Weapon base (attack parameters). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (EditCondition = "Type == EReceiverSlot::Weapon", EditConditionHides))
	TArray<FLootAttackStatRange> BaseStats;

	/** Weapon magazine (power sources R10). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (EditCondition = "Type == EReceiverSlot::Weapon", EditConditionHides))
	FLootIntRange MagazineSize = FLootIntRange(12, 12);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (EditCondition = "Type == EReceiverSlot::Weapon", EditConditionHides))
	FLootFloatRange ReloadTime = FLootFloatRange(1.5f, 1.5f);

	/** Grenade base, copied as is. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (EditCondition = "Type == EReceiverSlot::Grenade", EditConditionHides))
	FGrenadeParams Grenade;

	/** Shield base, copied as is. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (EditCondition = "Type == EReceiverSlot::Shield", EditConditionHides))
	FShieldParams Shield;
};
