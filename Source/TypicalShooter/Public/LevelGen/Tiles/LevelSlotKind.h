// What a slot of a tile, a door or a core takes (BiomeSettings R18, R19).

#pragma once

#include "CoreMinimal.h"
#include "Misc/EnumRange.h"
#include "LevelSlotKind.generated.h"

/** EArenaTriggerKind's values, then what else stands in slots. */
UENUM(BlueprintType)
enum class ELevelSlotKind : uint8
{
	/** Puzzle triggers by kind: a target to shoot (an AArenaTargetTrigger)... */
	Target,
	/** ... an object to destroy (an AArenaDestructibleTrigger)... */
	Destructible,
	/** ... a button (an AArenaButtonTrigger). */
	Button,
	/** A mechanism powered by a soul / battery (an ALevelMechanism). */
	Mechanism,
	/** An offer of a shop (an ALevelShopOffer). */
	ShopOffer,
	/** Where service robots bring their cargo (an ARecyclingStation): in a corner chamfer, open at floor level. */
	Station,
};
ENUM_RANGE_BY_FIRST_AND_LAST(ELevelSlotKind, ELevelSlotKind::Target, ELevelSlotKind::Station);
