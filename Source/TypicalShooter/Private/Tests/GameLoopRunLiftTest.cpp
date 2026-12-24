// Tests for the lobby's run lift (GameLoop R8): it departs only with every player inside, after its delay, once, to the
// run map with a new run seed.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/BoxComponent.h"
#include "GameFramework/DefaultPawn.h"
#include "GameFramework/PlayerController.h"
#include "GameLoop/GameLoopSettings.h"
#include "GameLoop/LobbyRunLift.h"
#include "GameLoop/RunTravel.h"
#include "Tests/ShootingTestFixture.h"

namespace GameLoopRunLiftTest
{
	struct FRunMapScope
	{
		UGameLoopSettings* Settings = GetMutableDefault<UGameLoopSettings>();
		FSoftObjectPath OldRunMap = Settings->RunMap;

		explicit FRunMapScope(const FString& Map) { Settings->RunMap = FSoftObjectPath(Map); }
		~FRunMapScope() { Settings->RunMap = OldRunMap; }
	};

	ADefaultPawn* SpawnPlayer(UWorld& World, const FVector& Location)
	{
		APlayerController* Controller = World.SpawnActor<APlayerController>();
		ADefaultPawn* Pawn = World.SpawnActor<ADefaultPawn>(Location, FRotator::ZeroRotator);
		Controller->Possess(Pawn);
		return Pawn;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopRunLiftWaitsForAllTest, "TypicalShooter.GameLoop.Lobby.RunLiftWaitsForAll", ShootingTest::Flags)
bool FGameLoopRunLiftWaitsForAllTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopRunLiftTest;
	const FRunMapScope Scope(TEXT("/Game/Maps/Lvl_Rooms.Lvl_Rooms"));
	const ShootingTest::FWorldFixture F(true);
	ALobbyRunLift* Lift = F.World->SpawnActor<ALobbyRunLift>(FVector::ZeroVector, FRotator::ZeroRotator);
	Lift->FindComponentByClass<UBoxComponent>()->SetBoxExtent(FVector(200.f, 200.f, 150.f));
	Lift->DepartDelay = 0.5f;
	TArray<FString> Travels;
	Lift->SetTravelOverride([&Travels](const FString& URL) { Travels.Add(URL); });

	TestFalse(TEXT("No players: nobody is inside"), Lift->AreAllPlayersInside());
	ADefaultPawn* First = SpawnPlayer(*F.World, FVector::ZeroVector);
	ADefaultPawn* Second = SpawnPlayer(*F.World, FVector(1000.f, 0.f, 0.f));
	TestTrue(TEXT("The first player is inside"), Lift->IsInside(First));
	TestFalse(TEXT("The second one is not"), Lift->IsInside(Second));

	F.Tick(1.f);
	TestFalse(TEXT("One player of two inside: waits"), Lift->IsDeparting());
	TestEqual(TEXT("No travel while waiting"), Travels.Num(), 0);

	Second->SetActorLocation(FVector(50.f, 50.f, 0.f));
	F.Tick(0.1f);
	TestTrue(TEXT("All inside: departing"), Lift->IsDeparting());
	TestEqual(TEXT("Not before the delay"), Travels.Num(), 0);

	Second->SetActorLocation(FVector(1000.f, 0.f, 0.f));
	F.Tick(0.1f);
	TestFalse(TEXT("Stepping out cancels"), Lift->IsDeparting());

	Second->SetActorLocation(FVector(50.f, 50.f, 0.f));
	for (int32 Step = 0; Step < 10; ++Step)
	{
		F.Tick(0.1f);
	}
	TestEqual(TEXT("Departs once"), Travels.Num(), 1);
	TestTrue(TEXT("Departed"), Lift->HasDeparted());
	if (Travels.Num() == 1)
	{
		FString Map, Options;
		Travels[0].Split(TEXT("?"), &Map, &Options);
		TestEqual(TEXT("To the run map"), Map, FString(TEXT("/Game/Maps/Lvl_Rooms")));
		TestTrue(TEXT("With a new run seed"), RunTravel::ParseRunSeed(TEXT("?") + Options) > 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopRunLiftNoRunMapTest, "TypicalShooter.GameLoop.Lobby.RunLiftNeedsRunMap", ShootingTest::Flags)
bool FGameLoopRunLiftNoRunMapTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopRunLiftTest;
	const FRunMapScope Scope{FString()};
	const ShootingTest::FWorldFixture F(true);
	ALobbyRunLift* Lift = F.World->SpawnActor<ALobbyRunLift>(FVector::ZeroVector, FRotator::ZeroRotator);
	Lift->FindComponentByClass<UBoxComponent>()->SetBoxExtent(FVector(200.f, 200.f, 150.f));
	Lift->DepartDelay = 0.f;
	int32 Travels = 0;
	Lift->SetTravelOverride([&Travels](const FString&) { ++Travels; });
	SpawnPlayer(*F.World, FVector::ZeroVector);
	F.Tick(0.5f);
	F.Tick(0.5f);
	TestEqual(TEXT("No run map: the lift stays"), Travels, 0);
	return true;
}

#endif
