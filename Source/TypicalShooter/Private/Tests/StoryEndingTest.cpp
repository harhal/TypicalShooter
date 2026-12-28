// Tests for the run's end with a chapter (ChapterEnding R8-R13): everybody sees the ending's comic, the last reader brings
// all to the lobby, nobody waits for who left; without a comic and after a defeat it ends as before.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameFramework/PlayerController.h"
#include "GameLoop/ComicScreenComponent.h"
#include "GameLoop/PlayerLifeComponent.h"
#include "GameLoop/RunOutcomeNoticeComponent.h"
#include "StoryTestFixture.h"
#include "Tests/GameLoopReturnTestFixture.h"
#include "Tests/ShootingTestFixture.h"

namespace StoryEndingTest
{
	/** A run in a chapter with two players, one of them dead. */
	struct FEnding
	{
		const GameLoopReturnTest::FSettingsScope Scope{GameLoopReturnTest::TestLobby, 1.f};
		const ShootingTest::FWorldFixture F{true};
		URunSession* Session = URunSession::Get(F.World);
		TSharedRef<TArray<FString>> Travels = GameLoopReturnTest::RecordTravel(*Session);
		UPlayerLifeComponent* Alive = nullptr;
		UPlayerLifeComponent* Dead = nullptr;
		TArray<APlayerController*> Players;

		explicit FEnding(const FGameplayTag Event)
		{
			Session->PickChapter({StoryTest::MakeChapter(Event)});
			for (int32 Index = 0; Index < 2; ++Index)
			{
				APlayerController* Player = Players.Add_GetRef(F.World->SpawnActor<APlayerController>());
				NewObject<UComicScreenComponent>(Player)->RegisterComponent();
				NewObject<URunOutcomeNoticeComponent>(Player)->RegisterComponent();
			}
			Session->BeginRun();
			Alive = F.SpawnWithComponent<UPlayerLifeComponent>();
			Dead = F.SpawnWithComponent<UPlayerLifeComponent>();
			Dead->Die();
		}

		UComicScreenComponent* Comic(const int32 Player) const { return UComicScreenComponent::Find(Players[Player]); }
		bool ShowsComics() const { return Comic(0)->IsOpen() && Comic(1)->IsOpen(); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryEndingAllReadTest, "TypicalShooter.Story.Ending.LastReaderEndsIt", ShootingTest::Flags)
bool FStoryEndingAllReadTest::RunTest(const FString& Parameters)
{
	const StoryEndingTest::FEnding Ending(StoryTest::FirstEvent());
	Ending.Session->WinRun();
	TestFalse(TEXT("Won: nobody can die any more"), Ending.Alive->IsMortal());
	if (!TestTrue(TEXT("Everybody sees the chapter's comic"), Ending.ShowsComics() && Ending.Comic(0)->GetComic()->Event == StoryTest::FirstEvent()))
	{
		return false;
	}
	Ending.F.Tick(3.f);
	TestEqual(TEXT("No time limit on reading"), Ending.Travels->Num(), 0);
	Ending.Comic(0)->Skip();
	Ending.F.Tick(3.f);
	TestEqual(TEXT("One is done: waits for the other"), Ending.Travels->Num(), 0);
	TestTrue(TEXT("... on the last page"), Ending.Comic(0)->IsOpen());
	Ending.Comic(1)->Skip();
	Ending.F.Tick(0.1f);
	TestEqual(TEXT("All done: to the lobby at once"), Ending.Travels->Num(), 1);
	Ending.F.Tick(3.f);
	TestEqual(TEXT("Only once"), Ending.Travels->Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryEndingLeaverTest, "TypicalShooter.Story.Ending.LeaverIsNotWaitedFor", ShootingTest::Flags)
bool FStoryEndingLeaverTest::RunTest(const FString& Parameters)
{
	const StoryEndingTest::FEnding Ending(StoryTest::FirstEvent());
	Ending.Session->WinRun();
	Ending.Comic(0)->Skip();
	Ending.F.Tick(0.1f);
	TestEqual(TEXT("The other still reads"), Ending.Travels->Num(), 0);
	Ending.Players[1]->Destroy();
	Ending.F.Tick(0.1f);
	TestEqual(TEXT("He left: to the lobby"), Ending.Travels->Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryEndingWithoutComicTest, "TypicalShooter.Story.Ending.WithoutComic", ShootingTest::Flags)
bool FStoryEndingWithoutComicTest::RunTest(const FString& Parameters)
{
	const StoryEndingTest::FEnding Ending(FGameplayTag::RequestGameplayTag(TEXT("Story")));
	Ending.Session->WinRun();
	TestFalse(TEXT("The event has no comic: none is shown"), Ending.Comic(0)->IsOpen());
	Ending.F.Tick(0.5f);
	TestEqual(TEXT("The end screen shows first"), Ending.Travels->Num(), 0);
	Ending.F.Tick(1.f);
	TestEqual(TEXT("After its delay: to the lobby"), Ending.Travels->Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryEndingLostTest, "TypicalShooter.Story.Ending.DefeatHasNoComic", ShootingTest::Flags)
bool FStoryEndingLostTest::RunTest(const FString& Parameters)
{
	const StoryEndingTest::FEnding Ending(StoryTest::FirstEvent());
	Ending.Alive->Die();
	TestEqual(TEXT("Lost"), Ending.Session->GetOutcome(), ERunOutcome::Lost);
	TestFalse(TEXT("No comic"), Ending.Comic(0)->IsOpen());
	Ending.F.Tick(1.5f);
	TestEqual(TEXT("To the lobby after the delay"), Ending.Travels->Num(), 1);
	return true;
}

#endif
