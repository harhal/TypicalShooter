// States of a level object (TileStates R1-R4, R11): a door, a mechanism, a trigger, an exit. The state is always derived
// from the conditions the object is in, never stored on its own, so a fight or a repair cannot lose what lies under it. Pure.

#pragma once

#include "CoreMinimal.h"
#include "TileState.generated.h"

UENUM(BlueprintType)
enum class ETileState : uint8
{
	/** Does not work at all. */
	Broken,
	/** A fight goes on in its room. */
	Sealed,
	/** Some source linked to it gives no power. */
	AwaitingPower,
	/** Has its power or needs none: can be used. */
	Ready,
};

/** What decides an object's state. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FTileConditions
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "State")
	bool bBroken = false;

	/** A fight goes on in its room. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "State")
	bool bFight = false;

	/** Every source linked to it gives power; true without sources. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "State")
	bool bPowered = true;
};

namespace TileStates
{
	/** Bits of the supported states; Ready is always among them. */
	TYPICALSHOOTER_API int32 MakeStates(std::initializer_list<ETileState> List);
	TYPICALSHOOTER_API bool Supports(int32 States, ETileState State);

	/** Broken over Sealed over AwaitingPower over Ready; a condition whose state is not supported is ignored (R3, R11). */
	TYPICALSHOOTER_API ETileState Resolve(const FTileConditions& Conditions, int32 SupportedStates);

	/** The player can use an object in State. */
	TYPICALSHOOTER_API bool CanUse(ETileState State);
}
