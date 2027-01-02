// Whom a tie parasite can sit on (TieParasite R1): an office worker nobody drives yet.

#pragma once

#include "CoreMinimal.h"

class AOfficeWorker;

namespace TieHosts
{
	TYPICALSHOOTER_API bool IsFree(const AOfficeWorker& Worker);

	/** The nearest free worker within Range of Seeker, none of Skipped; null: there is none. */
	TYPICALSHOOTER_API AOfficeWorker* FindNearest(const AActor& Seeker, float Range, const TArray<TWeakObjectPtr<const AActor>>& Skipped);
}
