// Somebody else moves this office worker (TieParasite, "transport"): the one who does puts this component on the worker on the server and
// takes it off again. The worker knows nothing of who drives it: it walks where it is told, around the level, and is blocked by what it
// meets. Other machines see it move through the replicated movement of the worker.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "OfficeWorkers/OfficeWorkerGait.h"
#include "OfficeWorkerDriveComponent.generated.h"

class AOfficeWorker;

UCLASS()
class TYPICALSHOOTER_API UOfficeWorkerDriveComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UOfficeWorkerDriveComponent();

	/** Server: takes the worker over; null: somebody drives it already. */
	static UOfficeWorkerDriveComponent* TakeOver(AOfficeWorker& Worker);

	static bool IsDriven(const AOfficeWorker& Worker);

	/** Follows Goal wherever it goes, stops NewStopWithin cm from it. */
	void WalkTo(const AActor& NewGoal, const FOfficeWorkerGait& NewGait, float NewStopWithin);

	void Stop();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void OnRegister() override;
	virtual void OnUnregister() override;

private:
	/** A standing worker is an obstacle to walk around; a walking one would cut its own way off. */
	void BlockWays(bool bBlock) const;
	void FindWay();
	/** The next place on the way, null data: the goal itself. */
	FVector GetNextPlace();
	/** Steps over low edges and slides along walls. */
	void Step(const FVector& Delta) const;

	TWeakObjectPtr<const AActor> Goal;
	FOfficeWorkerGait Gait;
	float StopWithin = 0.f;
	TArray<FVector> Way;
	float SinceWay = 0.f;
};
