// Tests for spectating after death in a run (GameLoop R13): a dead player watches a player still alive.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameFramework/DefaultPawn.h"
#include "GameFramework/PlayerController.h"
#include "GameLoop/PlayerLifeComponent.h"
#include "GameLoop/RunSession.h"
#include "GameLoop/RunSpectatorComponent.h"
#include "GameLoop/SpectatorTargets.h"
#include "Tests/ShootingTestFixture.h"

namespace GameLoopSpectateTest
{
	struct FPlayer
	{
		APlayerController* Controller = nullptr;
		APawn* Pawn = nullptr;
		UPlayerLifeComponent* Life = nullptr;
		URunSpectatorComponent* Spectator = nullptr;
	};

	FPlayer SpawnPlayer(const ShootingTest::FWorldFixture& F)
	{
		FPlayer P;
		P.Pawn = F.World->SpawnActor<ADefaultPawn>();
		P.Life = NewObject<UPlayerLifeComponent>(P.Pawn);
		P.Life->RegisterComponent();
		P.Controller = F.World->SpawnActor<APlayerController>();
		P.Spectator = NewObject<URunSpectatorComponent>(P.Controller);
		P.Spectator->RegisterComponent();
		P.Controller->Possess(P.Pawn);
		return P;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopSpectatorTargetsTest, "TypicalShooter.GameLoop.Death.SpectatorTargets", ShootingTest::Flags)
bool FGameLoopSpectatorTargetsTest::RunTest(const FString& Parameters)
{
	AActor* A = NewObject<AActor>();
	AActor* B = NewObject<AActor>();
	AActor* C = NewObject<AActor>();
	const TArray<AActor*> All = {A, B, C};
	TestNull(TEXT("Nobody to watch"), SpectatorTargets::Next({}, A, 1));
	TestEqual(TEXT("Not watching a candidate: the first"), SpectatorTargets::Next(All, nullptr, 1), A);
	TestEqual(TEXT("Step 0 keeps the current one"), SpectatorTargets::Next(All, B, 0), B);
	TestEqual(TEXT("Step forward"), SpectatorTargets::Next(All, B, 1), C);
	TestEqual(TEXT("Wraps forward"), SpectatorTargets::Next(All, C, 1), A);
	TestEqual(TEXT("Wraps back"), SpectatorTargets::Next(All, A, -1), C);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopSpectatesAliveTest, "TypicalShooter.GameLoop.Death.SpectatesAlive", ShootingTest::Flags)
bool FGameLoopSpectatesAliveTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopSpectateTest;
	const ShootingTest::FWorldFixture F(true);
	URunSession* Session = URunSession::Get(F.World);
	if (!TestNotNull(TEXT("Run session"), Session))
	{
		return false;
	}
	Session->BeginRun();
	const FPlayer Dead = SpawnPlayer(F);
	const FPlayer Second = SpawnPlayer(F);
	const FPlayer Third = SpawnPlayer(F);
	TestFalse(TEXT("Alive: not spectating"), Dead.Spectator->IsSpectating());

	Dead.Life->Die();
	TestTrue(TEXT("Dead: spectating"), Dead.Spectator->IsSpectating());
	const AActor* Watched = Dead.Controller->GetViewTarget();
	TestTrue(TEXT("Watches a player still alive"), Watched == Second.Pawn || Watched == Third.Pawn);

	Dead.Spectator->RequestStep(1);
	const AActor* Stepped = Dead.Controller->GetViewTarget();
	TestTrue(TEXT("A step watches the other alive player"), Stepped != Watched && (Stepped == Second.Pawn || Stepped == Third.Pawn));

	UPlayerLifeComponent::Find(Stepped)->Die();
	const AActor* Remaining = Dead.Controller->GetViewTarget();
	TestTrue(TEXT("The watched one died: the last alive one"), Remaining == Watched);
	const FPlayer& NewlyDead = Stepped == Second.Pawn ? Second : Third;
	TestTrue(TEXT("The newly dead one watches the last alive one too"), NewlyDead.Controller->GetViewTarget() == Watched);
	return true;
}

#endif
