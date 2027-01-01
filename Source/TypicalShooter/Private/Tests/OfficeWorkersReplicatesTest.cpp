// The look and the activity of an office worker over the network (OfficeWorkers R11), Play In Editor on Lvl_TestSandbox as a listen
// server with a client: the client sees the same person, so does a player who joins later.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/SkeletalMeshComponent.h"
#include "EngineUtils.h"
#include "Tests/NeoPlasmaNetScene.h"
#include "Tests/OfficeWorkersTestActor.h"

namespace OfficeWorkersReplicatesTest
{
	/** World shows the worker as the server has it. */
	bool SeesTheSame(const UWorld* World, const AOfficeWorker& Original)
	{
		const TActorIterator<AOfficeWorker> It(World);
		return It && It->GetLook().IsPicked() && It->GetLook() == Original.GetLook() && It->GetActivity() == Original.GetActivity()
			&& It->GetPartMesh(EOfficeWorkerSlot::Hair)->GetSkeletalMeshAsset() == Original.GetPartMesh(EOfficeWorkerSlot::Hair)->GetSkeletalMeshAsset()
			&& It->IsNeckGlowing() == Original.IsNeckGlowing() && OfficeWorkersTest::NeckGlow(**It) == OfficeWorkersTest::NeckGlow(Original)
			&& It->GetPartMesh(EOfficeWorkerSlot::Body)->GetSkeletalMeshAsset()
			&& It->GetPartMesh(EOfficeWorkerSlot::NeckImplant)->GetSkeletalMeshAsset()
			&& It->GetPartMesh(EOfficeWorkerSlot::NeckImplant)->GetSkeletalMeshAsset() == Original.GetPartMesh(EOfficeWorkerSlot::NeckImplant)->GetSkeletalMeshAsset();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOfficeWorkersReplicatesTest, "TypicalShooter.OfficeWorkers.Actor.Replicates", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FOfficeWorkersReplicatesTest::RunTest(const FString& Parameters)
{
	using namespace NeoPlasmaNetTest;
	const TSharedRef<FNetScene> Scene = Start(this);
	const TSharedRef<TWeakObjectPtr<AOfficeWorker>> Worker = MakeShared<TWeakObjectPtr<AOfficeWorker>>();
	const TFunction<bool()> AllSeeTheSame = [Scene, Worker]()
	{
		return Worker->IsValid() && Scene->Everybody([Worker](const UWorld* World) { return OfficeWorkersReplicatesTest::SeesTheSame(World, **Worker); });
	};
	WaitUntil(this, Scene, TEXT("A worker before the client's player"), 5.0, [Scene, Worker]()
	{
		const APawn* Pawn = Scene->FindCarrier();
		*Worker = Pawn ? OfficeWorkersTest::Spawn(*FNetScene::Server(), Pawn->GetActorLocation() + 200.0 * Pawn->GetActorForwardVector()) : nullptr;
		return Worker->IsValid();
	});
	WaitUntil(this, Scene, TEXT("Both see the same person"), 10.0, AllSeeTheSame);
	WaitUntil(this, Scene, TEXT("The look, the activity and the light of the neck change"), 1.0, [this, Worker]()
	{
		// Nothing to do differs from the activity of the blueprint, which every machine has without the network.
		TestNotNull(TEXT("The blueprint has an activity"), (*Worker)->GetActivity());
		(*Worker)->SetActivity(nullptr);
		const FOfficeWorkerLook Before = (*Worker)->GetLook();
		(*Worker)->PickLook(2);
		(*Worker)->SetNeckGlowing(true);
		return !((*Worker)->GetLook() == Before);
	});
	WaitUntil(this, Scene, TEXT("Both see the new ones"), 10.0, AllSeeTheSame);
	WaitUntil(this, Scene, TEXT("A third player joins"), 1.0, []() { GEditor->RequestLateJoin(); return true; });
	WaitUntil(this, Scene, TEXT("The third player is in"), 40.0, []() { return FNetScene::Clients().Num() == 2; });
	WaitUntil(this, Scene, TEXT("All three see the same person"), 10.0, AllSeeTheSame);
	Finish(Scene);
	return true;
}

#endif
