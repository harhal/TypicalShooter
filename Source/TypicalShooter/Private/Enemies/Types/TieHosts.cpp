#include "Enemies/Types/TieHosts.h"

#include "EngineUtils.h"
#include "Materialization/MaterializationComponent.h"
#include "OfficeWorkers/OfficeWorker.h"
#include "OfficeWorkers/OfficeWorkerDriveComponent.h"

bool TieHosts::IsFree(const AOfficeWorker& Worker)
{
	return !Worker.IsActorBeingDestroyed() && Worker.GetMaterialization()->GetPass() == EMaterializationPass::None && !UOfficeWorkerDriveComponent::IsDriven(Worker);
}

AOfficeWorker* TieHosts::FindNearest(const AActor& Seeker, const float Range, const TArray<TWeakObjectPtr<const AActor>>& Skipped)
{
	AOfficeWorker* Nearest = nullptr;
	double NearestDistSq = FMath::Square(Range);
	for (TActorIterator<AOfficeWorker> It(Seeker.GetWorld()); It; ++It)
	{
		const double DistSq = FVector::DistSquared(It->GetActorLocation(), Seeker.GetActorLocation());
		if (DistSq <= NearestDistSq && IsFree(**It) && !Skipped.Contains(*It))
		{
			Nearest = *It;
			NearestDistSq = DistSq;
		}
	}
	return Nearest;
}
