// Tests for the lobby station screens (GameLoop R4, R5, R7): stub texts, the meta shop's currency, the contracts board,
// and the controller's screen opening / closing by reach.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameFramework/DefaultPawn.h"
#include "GameFramework/PlayerController.h"
#include "GameLoop/LobbyStation.h"
#include "GameLoop/LobbyStationScreenComponent.h"
#include "Tests/ShootingTestFixture.h"
#include "UI/Slate/StationScreen.h"

namespace GameLoopStationScreenTest
{
	bool HasLine(const TArray<FText>& Lines, const FString& Expected)
	{
		return Lines.ContainsByPredicate([&Expected](const FText& Line) { return Line.ToString() == Expected; });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopStationScreenTest, "TypicalShooter.GameLoop.UI.StationScreen", ShootingTest::Flags)
bool FGameLoopStationScreenTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopStationScreenTest;
	for (const ELobbyStationKind Kind : {ELobbyStationKind::Wardrobe, ELobbyStationKind::Npc, ELobbyStationKind::Archive})
	{
		TestTrue(TEXT("A stub station says coming soon"), HasLine(StationScreenTexts::Lines(Kind, 0), TEXT("COMING SOON")));
	}
	TestFalse(TEXT("Hints name the close keys"), StationScreenTexts::Hints().IsEmpty());

	const TSharedRef<SStationScreen> Screen = SNew(SStationScreen)
		.Title(FText::FromString(TEXT("Archive"))).Kind(ELobbyStationKind::Archive);
	TestEqual(TEXT("Title"), Screen->GetTitle().ToString(), FString(TEXT("Archive")));
	TestTrue(TEXT("Screen lines"), HasLine(Screen->GetLines(), TEXT("COMING SOON")));

	// The controller's screen: opens on a station, closes out of reach.
	const ShootingTest::FWorldFixture F(true);
	APlayerController* Controller = F.World->SpawnActor<APlayerController>();
	ULobbyStationScreenComponent* Screens = NewObject<ULobbyStationScreenComponent>(Controller);
	Screens->RegisterComponent();
	ADefaultPawn* Pawn = F.World->SpawnActor<ADefaultPawn>(FVector::ZeroVector, FRotator::ZeroRotator);
	Controller->Possess(Pawn);
	ALobbyStation* Station = F.World->SpawnActor<ALobbyStation>(FVector(100.f, 0.f, 0.f), FRotator::ZeroRotator);
	Station->Kind = ELobbyStationKind::Archive;
	Station->ReachTolerance = 250.f;

	Screens->Open(Station);
	TestTrue(TEXT("Opened"), Screens->IsOpen());
	TestTrue(TEXT("Open: the player stands still, like in the inventory"), Controller->IsMoveInputIgnored() && Controller->IsLookInputIgnored());
	TestEqual(TEXT("Opened station"), Screens->GetOpenedStation(), Station);
	TestTrue(TEXT("In reach"), Screens->IsInReach());
	F.Tick(0.1f);
	TestTrue(TEXT("Stays open in reach"), Screens->IsOpen());

	Pawn->SetActorLocation(FVector(5000.f, 0.f, 0.f));
	F.Tick(0.1f);
	TestFalse(TEXT("Out of reach closes it"), Screens->IsOpen());
	TestFalse(TEXT("Closed: the player moves again"), Controller->IsMoveInputIgnored() || Controller->IsLookInputIgnored());

	Pawn->SetActorLocation(FVector::ZeroVector);
	Screens->Open(Station);
	Screens->Open(Station);
	Screens->Close();
	TestFalse(TEXT("Close"), Screens->IsOpen());
	TestFalse(TEXT("Reopening keeps the input balanced"), Controller->IsMoveInputIgnored());
	Screens->Open(nullptr);
	TestFalse(TEXT("No station: nothing opens"), Screens->IsOpen());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopShopShowsCurrencyTest, "TypicalShooter.GameLoop.UI.ShopShowsCurrency", ShootingTest::Flags)
bool FGameLoopShopShowsCurrencyTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopStationScreenTest;
	const TArray<FText> Lines = StationScreenTexts::Lines(ELobbyStationKind::MetaShop, 42);
	TestTrue(TEXT("The shop shows the meta currency"), HasLine(Lines, TEXT("BENEFITS POINTS: 42")));
	TestTrue(TEXT("Nothing to buy yet"), HasLine(Lines, TEXT("NOTHING TO BUY YET")));
	TestFalse(TEXT("The shop is no coming soon stub"), HasLine(Lines, TEXT("COMING SOON")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopContractsBoardTest, "TypicalShooter.GameLoop.UI.ContractsBoard", ShootingTest::Flags)
bool FGameLoopContractsBoardTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopStationScreenTest;
	const TArray<FText> Lines = StationScreenTexts::Lines(ELobbyStationKind::Contracts, 0);
	TestTrue(TEXT("The board shows the main contract"), HasLine(Lines, StationScreenTexts::MainContract().ToString()));
	TestTrue(TEXT("The main contract is about amending its terms"),
		StationScreenTexts::MainContract().ToString().Contains(TEXT("CONTRACT TERMS AMENDED")));
	return true;
}

#endif
