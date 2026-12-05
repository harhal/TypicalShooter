// Tests for UInteractionComponent's candidate list: interactive overlaps only, ordered from the owner's view point,
// selection stepping and the change delegate. Bare game world (no PIE), real async overlaps.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InteractionComponent.h"
#include "ItemsContainer.h"
#include "Components/SphereComponent.h"
#include "Tests/ShootingTestFixture.h"

namespace InteractionComponentTest
{
	struct FInteractionScene
	{
		ShootingTest::FWorldFixture Fixture{true};
		UInteractionComponent* Interaction = nullptr;
		AActor* Ahead = nullptr;
		AActor* Side = nullptr;
		AActor* Behind = nullptr;

		FInteractionScene()
		{
			// Viewer at the origin looking along +X (a plain actor's eyes = its location and rotation).
			Interaction = Fixture.SpawnWithComponent<UInteractionComponent>([](UInteractionComponent& Component)
			{
				Component.TraceDistance = 300.f;
				Component.DistanceWeight = 1.f;
				Component.AngleWeight = 1.f;
			});
			// A root component, so the viewer can be turned.
			AActor* Viewer = Interaction->GetOwner();
			USceneComponent* Root = NewObject<USceneComponent>(Viewer);
			Viewer->SetRootComponent(Root);
			Root->RegisterComponent();
			Side = SpawnContainer(FVector(0.f, 150.f, 0.f));
			Ahead = SpawnContainer(FVector(250.f, 0.f, 0.f));
			Behind = SpawnContainer(FVector(-100.f, 0.f, 0.f));
			SpawnNonInteractiveOverlap(FVector(50.f, 0.f, 0.f));
			SpawnContainer(FVector(2000.f, 0.f, 0.f)); // out of reach
		}

		AActor* SpawnContainer(const FVector& Location) const
		{
			return Fixture.World->SpawnActor<AItemsContainer>(Location, FRotator::ZeroRotator);
		}

		/** Overlaps the interaction channel but does not implement IPlayerInteractive. */
		void SpawnNonInteractiveOverlap(const FVector& Location) const
		{
			AActor* Actor = Fixture.World->SpawnActor<AActor>(Location, FRotator::ZeroRotator);
			USphereComponent* Sphere = NewObject<USphereComponent>(Actor);
			Sphere->SetCollisionObjectType(ECC_GameTraceChannel2);
			Sphere->SetCollisionResponseToAllChannels(ECR_Overlap);
			Actor->SetRootComponent(Sphere);
			Sphere->RegisterComponent();
			Sphere->SetWorldLocation(Location);
		}

		TArray<AActor*> Candidates() const
		{
			TArray<AActor*> Result;
			for (const TWeakObjectPtr<AActor>& Candidate : Interaction->GetCandidates())
			{
				Result.Add(Candidate.Get());
			}
			return Result;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInteractionComponentOrderTest, "TypicalShooter.Interaction.Component.Order",
	ShootingTest::Flags)
bool FInteractionComponentOrderTest::RunTest(const FString& Parameters)
{
	InteractionComponentTest::FInteractionScene Scene;
	Scene.Fixture.Tick(0.2f);

	// Scores (range 300): ahead 0.83, side 0.5 + 0.5, behind 0.33 + 1.
	TestEqual(TEXT("Interactive actors in reach, best first"), Scene.Candidates(), TArray<AActor*>{Scene.Ahead, Scene.Side, Scene.Behind});
	TestEqual(TEXT("First selected"), Scene.Interaction->GetSelectedCandidate(), Scene.Ahead);
	TestEqual(TEXT("Selected index"), Scene.Interaction->GetSelectedIndex(), 0);

	// Turn the viewer towards the side container: it becomes the best and stays selected (selection follows first).
	Scene.Interaction->GetOwner()->SetActorRotation(FRotator(0.f, 90.f, 0.f));
	Scene.Fixture.Tick(0.2f);
	// Facing +Y: side 0.5, behind 0.33 + 0.5, ahead 0.83 + 0.5.
	TestEqual(TEXT("Re-sorted after turning"), Scene.Candidates(), TArray<AActor*>{Scene.Side, Scene.Behind, Scene.Ahead});
	TestEqual(TEXT("Selection follows the first"), Scene.Interaction->GetSelectedCandidate(), Scene.Side);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInteractionComponentStepTest, "TypicalShooter.Interaction.Component.Step",
	ShootingTest::Flags)
bool FInteractionComponentStepTest::RunTest(const FString& Parameters)
{
	InteractionComponentTest::FInteractionScene Scene;
	Scene.Fixture.Tick(0.2f);

	int32 Changes = 0;
	Scene.Interaction->GetCandidatesChangedDelegate().AddLambda([&Changes]() { ++Changes; });

	Scene.Interaction->StepSelection(1);
	TestEqual(TEXT("Stepped down"), Scene.Interaction->GetSelectedCandidate(), Scene.Side);
	TestEqual(TEXT("Step notifies"), Changes, 1);

	Scene.Fixture.Tick(0.2f);
	TestEqual(TEXT("Nothing changed: no notification"), Changes, 1);

	// Turning around re-sorts the list, but the pinned selection stays.
	Scene.Interaction->GetOwner()->SetActorRotation(FRotator(0.f, 180.f, 0.f));
	Scene.Fixture.Tick(0.2f);
	TestEqual(TEXT("Behind is now first"), Scene.Candidates().IsEmpty() ? nullptr : Scene.Candidates()[0], Scene.Behind);
	TestEqual(TEXT("Pinned selection kept"), Scene.Interaction->GetSelectedCandidate(), Scene.Side);
	TestEqual(TEXT("Re-sort notifies"), Changes, 2);

	Scene.Side->Destroy();
	Scene.Fixture.Tick(0.2f);
	TestEqual(TEXT("Pinned actor gone: back to the first"), Scene.Interaction->GetSelectedCandidate(), Scene.Behind);
	return true;
}

#endif
