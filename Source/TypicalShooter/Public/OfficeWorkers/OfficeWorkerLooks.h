// Picks the look of an office worker out of a kit (OfficeWorkers R6-R10). Pure: the same kit, hand set parts and seed give
// the same look on any machine.

#pragma once

#include "CoreMinimal.h"
#include "OfficeWorkers/OfficeWorkerLook.h"

class UOfficeWorkerKit;

namespace OfficeWorkerLooks
{
	/**
	 * HandSet: slots decided by the one who placed the worker, None = without this part. They always win, even over a
	 * forbidden pair; the random parts are picked to go with them. Setting one slot changes the others only where the rules demand it.
	 */
	TYPICALSHOOTER_API FOfficeWorkerLook Pick(const UOfficeWorkerKit& Kit, const TMap<EOfficeWorkerSlot, FName>& HandSet, int32 Seed);
}
