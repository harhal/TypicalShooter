// Native gameplay tags of service robots and recycling stations (ServiceRobots): what a robot carries and the shape of a bay.

#pragma once

#include "NativeGameplayTags.h"

namespace RecyclingTags
{
	/** A unit is a full pile of scrap. */
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cargo_Scrap);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cargo_Bone);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cargo_Sulfur);

	/** The bay a scavenger fits into. */
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Bay_Scavenger);
}
