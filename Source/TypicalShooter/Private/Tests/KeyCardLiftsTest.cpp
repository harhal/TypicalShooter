// Tests for the key card at the lifts (BossArena R12, R13, R15): the doors open without it, no exit leads out before it is taken,
// one card powers every exit; a broken one stays broken.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BossArenaTestFixture.h"
#include "LevelExitTestContent.h"
#include "LevelGen/LevelKeyCard.h"
#include "LevelGen/States/LevelStateComponent.h"

namespace KeyCardLiftsTest
{
	FString GetName(ALevelExit& Exit) { return IPlayerInteractive::Execute_GetInteractionName(&Exit).ToString(); }

	/** Every exit waits for the same card. */
	void CheckWaiting(FAutomationTestBase& Test, const ALevelRoomsBuilder& Builder)
	{
		for (ALevelExit* Exit : Builder.GetExits())
		{
			const FString What = Exit->GetName() + TEXT(": ");
			Test.TestTrue(What + TEXT("awaits the card's power"), Exit->GetTileState() == ETileState::AwaitingPower
				&& Exit->GetStates()->GetSources().Contains(Builder.GetKeyCard()->GetStates()));
			Test.TestTrue(What + TEXT("its name asks for the card"), KeyCardLiftsTest::GetName(*Exit).Contains(TEXT("key card")));
			Test.TestTrue(What + TEXT("its sign too"), LevelExitTest::GetSignText(*Exit).Contains(TEXT("KEY CARD")));
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKeyCardLiftsTest, "TypicalShooter.KeyCard.Lifts", RunBuildTest::Flags)
bool FKeyCardLiftsTest::RunTest(const FString& Parameters)
{
	BossArenaTest::FBossLevel Level;
	ALevelRoomsBuilder* Builder = Level.Builder;
	ALevelKeyCard* Card = Builder->GetKeyCard();
	if (!TestNotNull(TEXT("The card"), Card) || !TestTrue(TEXT("A main and a bonus lift"), Builder->GetExits().Num() > 1))
	{
		return false;
	}
	KeyCardLiftsTest::CheckWaiting(*this, *Builder);

	const FLevelRoomLayout& Layout = Builder->GetLayout();
	const ALevelDoor* Door = Builder->GetDoors()[Layout.GetDoorsOf(Layout.MainExit)[0]];
	const FVector Cab = Level.In(Layout.GetElevatorCell(Layout.MainExit));
	APawn* Player = Level.SpawnPlayer(Layout.GetElevatorCell(Layout.MainExit));
	Player->SetActorLocation(FMath::Lerp(Cab, Door->GetActorLocation(), 0.8));
	Level.Fixture.Tick(1.f);
	TestTrue(TEXT("The lift's door opens without the card"), Door->GetStates()->CanUse() && Door->IsOpen());

	ALevelExit* Main = Builder->GetExits()[0];
	int32 Uses = 0;
	Main->GetUsedDelegate().AddLambda([&Uses](const ALevelExit*) { ++Uses; });
	Player->SetActorLocation(Cab);
	IPlayerInteractive::Execute_Interact(Main, EInteractionType::Enter);
	TestEqual(TEXT("No leaving without the card"), Uses, 0);

	ALevelExit* Broken = Builder->GetExits().Last();
	Broken->GetStates()->SetBroken(true);
	Player->Destroy(); // the fight waits for every player
	Level.BeatBoss();
	TestEqual(TEXT("The boss dead, the card still lies there"), Main->GetTileState(), ETileState::AwaitingPower);
	IPlayerInteractive::Execute_Interact(Card, EInteractionType::PickUp);
	TestEqual(TEXT("The card taken: ready"), Main->GetTileState(), ETileState::Ready);
	TestFalse(TEXT("Nothing asks for the card"), KeyCardLiftsTest::GetName(*Main).Contains(TEXT("key card")));
	TestEqual(TEXT("A broken lift stays broken"), Broken->GetTileState(), ETileState::Broken);
	return true;
}

#endif
