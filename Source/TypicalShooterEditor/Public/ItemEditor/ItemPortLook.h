// How a port is shown in the item editor: the colour and the name of what it takes. Null = the face has no port.

#pragma once

#include "CoreMinimal.h"

struct FGameplayTag;
struct FItemPort;

namespace ItemPortLook
{
	FLinearColor GetColor(const FItemPort* Port);
	FText GetName(const FItemPort* Port);
	/** A role by its description in the project settings, a kind of resource by its tag. */
	FText GetName(const FGameplayTag& Takes);
}
