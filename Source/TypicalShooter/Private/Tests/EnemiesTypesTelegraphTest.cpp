// Tests for the telegraph component (enemy tactics, block C, R22): a sign with a time on the server - progress, the end
// reported once, a cancel without it - and on a client the replicated sign with its marker, ended only by the server.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/StaticMeshComponent.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Tests/ShootingTestFixture.h"
#include "UObject/UnrealType.h"

namespace EnemiesTypesTelegraphTest
{
	struct FListener
	{
		int32 Changes = 0;
		TArray<EEnemyTelegraphKind> Finished;
		void Listen(UEnemyTelegraphComponent& Telegraph)
		{
			Telegraph.GetChangedDelegate().AddLambda([this] { ++Changes; });
			Telegraph.GetFinishedDelegate().AddLambda([this](const EEnemyTelegraphKind Kind) { Finished.Add(Kind); });
		}
	};

	/** An actor with a root (the marker hangs on it) and the telegraph. */
	UEnemyTelegraphComponent* Spawn(const ShootingTest::FWorldFixture& F)
	{
		AActor* Actor = F.World->SpawnActor<AActor>();
		USceneComponent* Root = NewObject<USceneComponent>(Actor);
		Actor->SetRootComponent(Root);
		Root->RegisterComponent();
		UEnemyTelegraphComponent* Telegraph = NewObject<UEnemyTelegraphComponent>(Actor);
		Telegraph->RegisterComponent();
		return Telegraph;
	}

	bool IsMarkerShown(const UEnemyTelegraphComponent& Telegraph)
	{
		return Telegraph.GetMarker() && Telegraph.GetMarker()->IsVisible();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesTelegraphTimingTest, "TypicalShooter.Enemies.Types.Telegraph.Timing", ShootingTest::Flags)
bool FEnemiesTypesTelegraphTimingTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesTelegraphTest;
	const ShootingTest::FWorldFixture F(true);
	UEnemyTelegraphComponent* Telegraph = Spawn(F);
	FListener Listener;
	Listener.Listen(*Telegraph);
	TestFalse(TEXT("Nothing at first"), Telegraph->IsTelegraphing());
	TestFalse(TEXT("No marker at first"), IsMarkerShown(*Telegraph));

	Telegraph->Start(EEnemyTelegraphKind::WindUp, 1.f);
	TestTrue(TEXT("Started"), Telegraph->IsTelegraphing() && Telegraph->GetKind() == EEnemyTelegraphKind::WindUp);
	TestEqual(TEXT("Start told"), Listener.Changes, 1);
	TestEqual(TEXT("Full time left"), Telegraph->GetRemaining(), 1.f, 0.01f);
	TestTrue(TEXT("The marker shows it"), IsMarkerShown(*Telegraph));

	F.Tick(0.5f);
	TestEqual(TEXT("Halfway"), Telegraph->GetProgress(), 0.5f, 0.05f);
	TestEqual(TEXT("Not over yet"), Listener.Finished.Num(), 0);

	F.Tick(0.6f);
	TestFalse(TEXT("Over"), Telegraph->IsTelegraphing());
	TestTrue(TEXT("The end reported once, with its kind"), Listener.Finished.Num() == 1 && Listener.Finished[0] == EEnemyTelegraphKind::WindUp);
	TestEqual(TEXT("End told"), Listener.Changes, 2);
	TestFalse(TEXT("The marker is gone"), IsMarkerShown(*Telegraph));
	F.Tick(0.5f);
	TestEqual(TEXT("Reported only once"), Listener.Finished.Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesTelegraphCancelTest, "TypicalShooter.Enemies.Types.Telegraph.Cancel", ShootingTest::Flags)
bool FEnemiesTypesTelegraphCancelTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesTelegraphTest;
	const ShootingTest::FWorldFixture F(true);
	UEnemyTelegraphComponent* Telegraph = Spawn(F);
	FListener Listener;
	Listener.Listen(*Telegraph);
	Telegraph->Start(EEnemyTelegraphKind::Channel, 1.f, FVector(10.f, 20.f, 0.f), Telegraph->GetOwner());
	TestEqual(TEXT("The spot kept"), FVector(Telegraph->GetTelegraph().Location), FVector(10.f, 20.f, 0.f));
	TestTrue(TEXT("The target kept"), Telegraph->GetTelegraph().Target == Telegraph->GetOwner());

	F.Tick(0.3f);
	Telegraph->Start(EEnemyTelegraphKind::Channel, 1.f);
	TestEqual(TEXT("A restart runs the full time again"), Telegraph->GetRemaining(), 1.f, 0.01f);
	TestEqual(TEXT("A replaced telegraph does not go off"), Listener.Finished.Num(), 0);

	Telegraph->Cancel();
	TestFalse(TEXT("Cancelled"), Telegraph->IsTelegraphing());
	TestFalse(TEXT("No marker"), IsMarkerShown(*Telegraph));
	F.Tick(1.5f);
	TestEqual(TEXT("A cancelled telegraph does not go off"), Listener.Finished.Num(), 0);
	TestEqual(TEXT("Start, restart, cancel told"), Listener.Changes, 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesTelegraphClientTest, "TypicalShooter.Enemies.Types.Telegraph.Client", ShootingTest::Flags)
bool FEnemiesTypesTelegraphClientTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesTelegraphTest;
	const ShootingTest::FWorldFixture F(true);
	UEnemyTelegraphComponent* Telegraph = Spawn(F);
	Telegraph->GetOwner()->SetRole(ROLE_SimulatedProxy);
	TestTrue(TEXT("Replicated"), Telegraph->GetIsReplicated());
	const FStructProperty* Property = CastField<FStructProperty>(UEnemyTelegraphComponent::StaticClass()->FindPropertyByName(TEXT("Telegraph")));
	if (!TestTrue(TEXT("The state is a replicated property"), Property && Property->HasAnyPropertyFlags(CPF_Net)))
	{
		return false;
	}
	FListener Listener;
	Listener.Listen(*Telegraph);

	Telegraph->Start(EEnemyTelegraphKind::Mark, 1.f);
	TestFalse(TEXT("A client does not start one itself"), Telegraph->IsTelegraphing());

	// The server's state arrives.
	FEnemyTelegraph Arrived;
	Arrived.Kind = EEnemyTelegraphKind::Mark;
	Arrived.StartTime = F.World->GetTimeSeconds();
	Arrived.Duration = 1.f;
	Arrived.Serial = 1;
	*Property->ContainerPtrToValuePtr<FEnemyTelegraph>(Telegraph) = Arrived;
	Telegraph->ProcessEvent(Telegraph->FindFunctionChecked(TEXT("OnRep_Telegraph")), nullptr);
	TestTrue(TEXT("The client shows it"), Telegraph->IsTelegraphing() && Telegraph->GetKind() == EEnemyTelegraphKind::Mark);
	TestEqual(TEXT("Told on the client"), Listener.Changes, 1);
	TestTrue(TEXT("The client's marker"), IsMarkerShown(*Telegraph));

	F.Tick(1.3f);
	TestEqual(TEXT("A client reports no end: the server makes the attack"), Listener.Finished.Num(), 0);

	*Property->ContainerPtrToValuePtr<FEnemyTelegraph>(Telegraph) = FEnemyTelegraph();
	Telegraph->ProcessEvent(Telegraph->FindFunctionChecked(TEXT("OnRep_Telegraph")), nullptr);
	TestFalse(TEXT("The server's end arrives"), Telegraph->IsTelegraphing());
	TestFalse(TEXT("The client's marker is gone"), IsMarkerShown(*Telegraph));
	TestEqual(TEXT("End told on the client"), Listener.Changes, 2);
	return true;
}

#endif
