// How a port is shown in the item editor: the colour and the name of what it takes. Null = the face has no port.

#pragma once

#include "CoreMinimal.h"

struct FGameplayTag;
struct FItemPort;

namespace ItemPortLook
{
	FLinearColor GetColor(const FItemPort* Port);
	FText GetName(const FItemPort* Port);
	/** Of a role or a kind of items, as the project settings describe it. */
	FText GetName(const FGameplayTag& Takes);
}
