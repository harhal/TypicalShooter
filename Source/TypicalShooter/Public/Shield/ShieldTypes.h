// Shield data (receiver abilities R17, R18): the receiver base (FShieldParams), what a raised shield works with
// (FShieldSnapshot, fixed at activation) and shield behaviors (instanced structs; v1: block).

#pragma once

#include "CoreMinimal.h"
#include "Curses/ReceiverCurse.h"
#include "Shooting/ShotDamage.h"
#include "StructUtils/InstancedStruct.h"
#include "ShieldTypes.generated.h"

class UAbilitySystemComponent;
struct FCharacterStatValues;

/** What a raised shield does with a hit. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FShieldBehavior
{
	GENERATED_BODY()

	virtual ~FShieldBehavior() = default;

	/** Takes what the shield stops out of InOutDamage, spending InOutCapacity. */
	virtual void Absorb(FShotDamage& InOutDamage, float& InOutCapacity) const {}
};

/** Block: the capacity soaks up incoming damage of every type; what it cannot hold passes on (R18). */
USTRUCT(BlueprintType, meta = (DisplayName = "Block"))
struct TYPICALSHOOTER_API FBlockShieldBehavior : public FShieldBehavior
{
	GENERATED_BODY()

	virtual void Absorb(FShotDamage& InOutDamage, float& InOutCapacity) const override;
};

/** Base parameters of a shield receiver (R17, R18). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FShieldParams
{
	GENERATED_BODY()

	FShieldParams();

	/** Damage the shield can stop. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shield", meta = (ClampMin = 0))
	float Capacity = 60.f;

	/** How long a raised shield holds, seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shield", meta = (ClampMin = 0, Units = "s"))
	float Duration = 4.f;

	/** Time after the shield goes down before it can be raised again, seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shield", meta = (ClampMin = 0, Units = "s"))
	float Cooldown = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shield", meta = (ExcludeBaseStruct))
	TInstancedStruct<FShieldBehavior> Behavior;
};

/** A raised shield's parameters with the shield stats applied, fixed when it is raised. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FShieldSnapshot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Shield")
	float Capacity = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Shield")
	float Duration = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Shield")
	float Cooldown = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Shield")
	TInstancedStruct<FShieldBehavior> Behavior;

	/** Curse of the shield receiver (R21); empty = none. */
	UPROPERTY(BlueprintReadOnly, Category = "Shield")
	TInstancedStruct<FReceiverCurse> Curse;

	/** Shield Strength scales the capacity, Shield Duration the duration, Shield Cooldown shortens the cooldown. */
	static FShieldSnapshot Make(const FShieldParams& Params, const FCharacterStatValues& Bonuses);
	static FShieldSnapshot Make(const FShieldParams& Params, const UAbilitySystemComponent& Owner);
};
