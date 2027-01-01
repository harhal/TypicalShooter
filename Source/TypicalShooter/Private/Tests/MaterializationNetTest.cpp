// The materialization circle over the network (Docs/Features/Materialization.md R13), Play In Editor on Lvl_TestSandbox as a listen
// server with a client: who joins in the middle of a pass sees the rest of it, who comes after it sees the result.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "EngineUtils.h"
#include "Materialization/MaterializationSettings.h"
#include "ServerClock.h"
#include "Tests/NeoPlasmaNetScene.h"
#include "Tests/TestMaterializationListener.h"

namespace MaterializationNetTest
{
	using FNetScene = NeoPlasmaNetTest::FNetScene;
	using EPass = EMaterializationPass;

	/** A pass long enough for a player to join in the middle of it; the project's times come back with Restore. */
	struct FTimes
	{
		const float RiseTime = GetDefault<UMaterializationSettings>()->RiseTime;

		void MakeLong() const { GetMutableDefault<UMaterializationSettings>()->RiseTime = 60.f; }
		void Restore() const { GetMutableDefault<UMaterializationSettings>()->RiseTime = RiseTime; }
	};

	struct FStage
	{
		TWeakObjectPtr<ATestMaterializingActor> Actor;
		double Started = 0.0;

		/** bHidden: the clients do not get it yet. */
		void Spawn(const bool bHidden)
		{
			ATestMaterializingActor* New = FNetScene::Server()->SpawnActorDeferred<ATestMaterializingActor>(ATestMaterializingActor::StaticClass(), FTransform::Identity);
			New->SetReplicates(!bHidden);
			New->FinishSpawning(FTransform::Identity);
			Started = ServerClock::Now(FNetScene::Server());
			New->Circle->Appear();
			Actor = New;
		}
	};

	/** The copies in World that were told of Count passes. */
	int32 CountTold(const UWorld* World, const int32 Passes)
	{
		int32 Found = 0;
		for (TActorIterator<ATestMaterializingActor> It(World); It; ++It)
		{
			Found += It->HasActorBegunPlay() && It->Heard->Started.Num() == Passes ? 1 : 0;
		}
		return Found;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMaterializationLateJoinerTest, "TypicalShooter.Materialization.LateJoinerSeesTheRest", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FMaterializationLateJoinerTest::RunTest(const FString& Parameters)
{
	using namespace NeoPlasmaNetTest;
	using namespace MaterializationNetTest;
	const TSharedRef<FNetScene> Scene = Start(this);
	const TSharedRef<FStage> Stage = MakeShared<FStage>();
	const TSharedRef<FTimes> Times = MakeShared<FTimes>();
	WaitUntil(this, Scene, TEXT("Somebody appears where the client does not see it"), 1.0, [Stage]() { Stage->Spawn(true); return true; });
	WaitUntil(this, Scene, TEXT("It is whole, and the client gets it"), 10.0, [Stage]()
	{
		// The client's clock is a little behind the server's: over for it, too.
		const bool bOver = ServerClock::Now(FNetScene::Server()) - Stage->Started > GetDefault<UMaterializationSettings>()->GetPassTime() + 0.5;
		if (bOver)
		{
			Stage->Actor->SetReplicates(true);
		}
		return bOver;
	});
	WaitUntil(this, Scene, TEXT("The client has it and was told of no pass"), 10.0, [Scene]()
	{
		const TActorIterator<ATestMaterializingActor> It(FNetScene::Clients()[0]);
		Scene->Missing = It ? FString::Printf(TEXT("told %d times, %.2f s in"), It->Heard->Started.Num(), It->Heard->LastElapsed) : TEXT("no actor");
		return CountTold(FNetScene::Clients()[0], 0) == 1;
	});
	WaitUntil(this, Scene, TEXT("Another one begins a long pass"), 1.0, [Stage, Times]()
	{
		Stage->Actor->Destroy();
		Times->MakeLong();
		Stage->Spawn(false);
		return true;
	});
	WaitUntil(this, Scene, TEXT("The client is told at once"), 10.0, [this]()
	{
		const bool bTold = CountTold(FNetScene::Clients()[0], 1) == 1;
		if (bTold)
		{
			for (TActorIterator<ATestMaterializingActor> It(FNetScene::Clients()[0]); It; ++It)
			{
				TestTrue(TEXT("From its start"), It->Heard->Started.IsEmpty() || It->Heard->LastElapsed < 1.f);
			}
		}
		return bTold;
	});
	WaitUntil(this, Scene, TEXT("Time passes"), 10.0, [Stage]() { return ServerClock::Now(FNetScene::Server()) - Stage->Started > 3.0; });
	WaitUntil(this, Scene, TEXT("A third player joins"), 1.0, []() { GEditor->RequestLateJoin(); return true; });
	WaitUntil(this, Scene, TEXT("The third player is in"), 40.0, []() { return FNetScene::Clients().Num() == 2; });
	WaitUntil(this, Scene, TEXT("All see the pass where it is"), 10.0, [Scene, Stage]()
	{
		return Scene->Everybody([](const UWorld* World) { return CountTold(World, 1) == 1; });
	});
	WaitUntil(this, Scene, TEXT("The joined one was told how far it is"), 1.0, [this]()
	{
		float Latest = 0.f;
		for (const UWorld* World : FNetScene::Clients())
		{
			for (TActorIterator<ATestMaterializingActor> It(World); It; ++It)
			{
				TestTrue(TEXT("It still appears"), It->Circle->GetPass() == EPass::Appear);
				Latest = FMath::Max(Latest, It->Heard->LastElapsed);
			}
		}
		TestTrue(FString::Printf(TEXT("More than 3 s in, less than the pass: %.1f"), Latest), Latest > 2.9f && Latest < 60.f);
		return true;
	});
	Finish(Scene);
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Times]() { Times->Restore(); return true; }));
	return true;
}

#endif
