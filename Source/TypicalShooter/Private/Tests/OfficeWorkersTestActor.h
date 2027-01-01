// The blueprint of the office worker for its tests, spawned with parts set by hand.

#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "OfficeWorkers/OfficeWorker.h"
#include "OfficeWorkers/OfficeWorkerKit.h"

namespace OfficeWorkersTest
{
	inline UClass* LoadWorkerClass()
	{
		return LoadClass<AOfficeWorker>(nullptr, TEXT("/Game/Characters/Blueprints/Common/Common/Common/BP_OfficeWorker.BP_OfficeWorker_C"));
	}

	inline const UOfficeWorkerKit* LoadKit()
	{
		const UClass* Class = LoadWorkerClass();
		return Class ? Class->GetDefaultObject<AOfficeWorker>()->GetKit() : nullptr;
	}

	/** Parts chosen by hand and a seed, set before it begins to play. */
	inline AOfficeWorker* Spawn(UWorld& World, const FVector& Location, const TMap<EOfficeWorkerSlot, FName>& HandSet = {}, int32 Seed = 1)
	{
		AOfficeWorker* Worker = World.SpawnActorDeferred<AOfficeWorker>(LoadWorkerClass(), FTransform(Location));
		if (Worker)
		{
			*FindFProperty<FMapProperty>(AOfficeWorker::StaticClass(), TEXT("HandSet"))->ContainerPtrToValuePtr<TMap<EOfficeWorkerSlot, FName>>(Worker) = HandSet;
			*FindFProperty<FIntProperty>(AOfficeWorker::StaticClass(), TEXT("Seed"))->ContainerPtrToValuePtr<int32>(Worker) = Seed;
			Worker->FinishSpawning(FTransform(Location));
		}
		return Worker;
	}

	/** How strongly the inserts of the neck implant glow on this machine; -1 = the material has no such parameter. */
	inline float NeckGlow(const AOfficeWorker& Worker)
	{
		float Glow = -1.f;
		const UMaterialInterface* Material = Worker.GetPartMesh(EOfficeWorkerSlot::NeckImplant)->GetMaterial(0);
		return Material && Material->GetScalarParameterValue(Worker.GetKit()->Neck.GlowParameter, Glow) ? Glow : -1.f;
	}
}

#endif
