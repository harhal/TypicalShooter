// What the buffer's body reacts to (Docs/Features/BufferBody.md R5, R7).

#pragma once

#include "CoreMinimal.h"
#include "BufferBodyReaction.generated.h"

/** The stronger one wins: a later one in the list. */
UENUM(BlueprintType)
enum class EBufferBodyReaction : uint8
{
	None,
	LinkBreak,
	Stagger,
	Death,
};
