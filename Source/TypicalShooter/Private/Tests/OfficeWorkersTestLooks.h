// Looks picked from a kit by many seeds, and how often a part is among them.

#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "OfficeWorkers/OfficeWorkerLooks.h"
#include "Tests/OfficeWorkersTestKit.h"

namespace OfficeWorkersTest
{
	constexpr int32 Seeds = 400;

	inline TArray<FOfficeWorkerLook> PickMany(const UOfficeWorkerKit& Kit, const TMap<EOfficeWorkerSlot, FName>& HandSet = {})
	{
		TArray<FOfficeWorkerLook> Looks;
		for (int32 Seed = 0; Seed < Seeds; ++Seed)
		{
			Looks.Add(OfficeWorkerLooks::Pick(Kit, HandSet, Seed));
		}
		return Looks;
	}

	inline int32 Count(const TArray<FOfficeWorkerLook>& Looks, EOfficeWorkerSlot Slot, FName Part)
	{
		return Looks.FilterByPredicate([Slot, Part](const FOfficeWorkerLook& Look) { return Look.GetPart(Slot) == Part; }).Num();
	}
}

#endif
