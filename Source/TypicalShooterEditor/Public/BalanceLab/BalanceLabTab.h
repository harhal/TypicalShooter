// The editor tab of the balance lab.

#pragma once

#include "CoreMinimal.h"

namespace BalanceLabTab
{
	/** The tab and its entry in the Tools menu. */
	void Register();
	void Unregister();
	TYPICALSHOOTEREDITOR_API void Open();
}
