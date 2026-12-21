// Tests for the lobby stations (GameLoop R3): each kind has its action in the interaction list and a name.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameLoop/LobbyStation.h"
#include "InteractionComponent.h"
#include "Tests/ShootingTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopLobbyStationLabelsTest, "TypicalShooter.GameLoop.Lobby.StationLabels", ShootingTest::Flags)
bool FGameLoopLobbyStationLabelsTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const TPair<ELobbyStationKind, const TCHAR*> Expected[] = {
		{ELobbyStationKind::MetaShop, TEXT("TRADE · Meta shop")},
		{ELobbyStationKind::Wardrobe, TEXT("CUSTOMIZE · Wardrobe")},
		{ELobbyStationKind::Npc, TEXT("TALK · Colleague")},
		{ELobbyStationKind::Archive, TEXT("READ · Archive")},
		{ELobbyStationKind::Contracts, TEXT("REVIEW · Contracts")}};
	for (const TPair<ELobbyStationKind, const TCHAR*>& Entry : Expected)
	{
		ALobbyStation* Station = F.World->SpawnActor<ALobbyStation>();
		Station->Kind = Entry.Key;
		TestEqual(FString::Printf(TEXT("Row of %s"), Entry.Value), UInteractionComponent::GetCandidateLabel(Station).ToString(), FString(Entry.Value));
	}

	ALobbyStation* Named = F.World->SpawnActor<ALobbyStation>();
	Named->Kind = ELobbyStationKind::Npc;
	Named->DisplayName = FText::FromString(TEXT("Imp from HR"));
	TestEqual(TEXT("A set name wins"), UInteractionComponent::GetCandidateLabel(Named).ToString(), FString(TEXT("TALK · Imp from HR")));
	TestEqual(TEXT("The screen title is the name"), Named->GetDisplayName().ToString(), FString(TEXT("Imp from HR")));
	return true;
}

#endif
