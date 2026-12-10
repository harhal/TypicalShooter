// The hacker's default debuff (enemy tactics R16, open question: a disabled receiver slot): one random slot of the target
// that is ready and holds a receiver (any ready one if it has no power grid) is put on cooldown for Duration.

#pragma once

#include "CoreMinimal.h"
#include "PowerGrid/ReceiverSlots.h"

class AActor;

namespace EnemyHack
{
	/** Server: the disabled slot, unset if the target has no slot cooldowns or every slot is busy already. */
	TYPICALSHOOTER_API TOptional<EReceiverSlot> DisableRandomSlot(AActor& Target, float Duration);
}
