// Tests for the story's comics (ChapterEnding R9, R14): the comic of an event, paging, the screen, the project's comics.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameFramework/PlayerController.h"
#include "GameLoop/ComicScreenComponent.h"
#include "GameLoop/StoryIntro.h"
#include "Story/StoryComics.h"
#include "Story/StorySettings.h"
#include "StoryTestFixture.h"
#include "Tests/ShootingTestFixture.h"
#include "Story/ComicScreen.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryComicForEventTest, "TypicalShooter.Story.Comic.ForEvent", ShootingTest::Flags)
bool FStoryComicForEventTest::RunTest(const FString& Parameters)
{
	const UStoryComic* Comic = StoryTest::MakeComic(StoryTest::FirstEvent(), 2);
	const UStoryComic* Empty = StoryTest::MakeComic(StoryTest::SecondEvent(), 0);
	TestTrue(TEXT("The event's comic"), StoryComics::FindForEvent({nullptr, Empty, Comic}, StoryTest::FirstEvent()) == Comic);
	TestNull(TEXT("No pages: nothing to show"), StoryComics::FindForEvent({Empty, Comic}, StoryTest::SecondEvent()));
	TestNull(TEXT("No event: no comic"), StoryComics::FindForEvent({Comic, StoryTest::MakeComic(FGameplayTag(), 1)}, FGameplayTag()));

	TestEqual(TEXT("A usable list"), StoryComics::Validate({Comic}).Num(), 0);
	TestEqual(TEXT("Not set, no pages, no event, the same event twice: a problem each"), StoryComics::Validate({Comic, nullptr, Empty,
		StoryTest::MakeComic(FGameplayTag(), 1), StoryTest::MakeComic(StoryTest::FirstEvent(), 1)}).Num(), 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryComicPagesTest, "TypicalShooter.Story.Comic.Pages", ShootingTest::Flags)
bool FStoryComicPagesTest::RunTest(const FString& Parameters)
{
	FComicReading Reading{3};
	Reading.Step(-1);
	TestEqual(TEXT("No page before the first"), Reading.Page, 0);
	Reading.Step(1);
	Reading.Step(1);
	Reading.Step(1);
	TestEqual(TEXT("Paging stops at the last"), Reading.Page, 2);
	TestFalse(TEXT("... and does not finish"), Reading.bFinished);
	Reading.Step(-1);
	Reading.Confirm();
	TestTrue(TEXT("Confirm: the next page"), Reading.Page == 2 && !Reading.bFinished);
	Reading.Confirm();
	TestTrue(TEXT("Confirm on the last page: finished"), Reading.Page == 2 && Reading.bFinished);

	FComicReading Skipped{3};
	Skipped.Skip();
	TestTrue(TEXT("Skipped: finished on the last page"), Skipped.Page == 2 && Skipped.bFinished);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryComicScreenTest, "TypicalShooter.Story.Comic.Screen", ShootingTest::Flags)
bool FStoryComicScreenTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	APlayerController* Controller = F.World->SpawnActor<APlayerController>();
	UComicScreenComponent* Comics = NewObject<UComicScreenComponent>(Controller);
	Comics->RegisterComponent();
	int32 Finishes = 0;
	const auto Play = [&]() { Comics->Play(*StoryTest::MakeComic(StoryTest::FirstEvent(), 2), FSimpleDelegate::CreateLambda([&Finishes] { ++Finishes; })); };
	Play();
	if (!TestTrue(TEXT("The comic is on the screen"), Comics->IsOpen() && Comics->GetScreen().IsValid()))
	{
		return false;
	}
	TestTrue(TEXT("The player stands still"), Controller->IsMoveInputIgnored() && Controller->IsLookInputIgnored());
	TestEqual(TEXT("The first page"), Comics->GetScreen()->GetText().ToString(), FString(TEXT("1")));
	const FString FirstNumber = Comics->GetScreen()->GetPageNumber().ToString();
	Comics->SetCovered(true);
	Comics->Confirm();
	TestEqual(TEXT("Covered by another screen: no paging"), Comics->GetReading().Page, 0);
	Comics->SetCovered(false);
	Controller->ResetIgnoreInputFlags();
	F.Tick(0.1f);
	TestTrue(TEXT("Uncovered: still held"), Controller->IsMoveInputIgnored());
	Comics->Confirm();
	TestEqual(TEXT("The second page"), Comics->GetScreen()->GetText().ToString(), FString(TEXT("2")));
	TestNotEqual(TEXT("... with its number"), Comics->GetScreen()->GetPageNumber().ToString(), FirstNumber);
	TestEqual(TEXT("Not finished yet"), Finishes, 0);
	Comics->Confirm();
	Comics->Confirm();
	Comics->Skip();
	TestEqual(TEXT("Finished once"), Finishes, 1);
	TestTrue(TEXT("Stays on the last page, waiting"), Comics->IsOpen()
		&& Comics->GetScreen()->GetHints().EqualTo(GetDefault<UStorySettings>()->WaitingText));
	Comics->Close();
	TestFalse(TEXT("Closed"), Comics->IsOpen() || Controller->IsMoveInputIgnored() || Controller->IsLookInputIgnored());

	Play();
	Comics->Skip();
	TestEqual(TEXT("Skipping finishes too"), Finishes, 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryComicLobbyIntroTest, "TypicalShooter.Story.Comic.LobbyIntro", ShootingTest::Flags)
bool FStoryComicLobbyIntroTest::RunTest(const FString& Parameters)
{
	const FGameplayTag Event = GetDefault<UStorySettings>()->LobbyEvent;
	if (!TestNotNull(TEXT("The first visit to the lobby has a comic"), StoryComics::FindForEvent(Event)))
	{
		return false;
	}
	const ShootingTest::FWorldFixture F(true);
	UComicScreenComponent* Comics = NewObject<UComicScreenComponent>(F.World->SpawnActor<APlayerController>());
	Comics->RegisterComponent();
	UGameplayStatics::DeleteGameInSlot(StoryTest::SaveSlot, 0);
	UMetaProgressSubsystem* Progress = StoryTest::LoadProgress();

	StoryIntro::Play(*Comics, *Progress);
	TestTrue(TEXT("The first visit: the comic"), Comics->IsOpen() && Comics->GetComic()->Event == Event);
	TestFalse(TEXT("Not over before it is read: leaving the game shows it again"), StoryTest::LoadProgress()->GetStoryEvents().HasTagExact(Event));
	Comics->Skip();
	TestFalse(TEXT("Read or skipped: closed at once, nobody is waited for"), Comics->IsOpen());
	TestTrue(TEXT("... and saved"), StoryTest::LoadProgress()->GetStoryEvents().HasTagExact(Event));
	StoryIntro::Play(*Comics, *Progress);
	TestFalse(TEXT("The next visit: no comic"), Comics->IsOpen());
	UGameplayStatics::DeleteGameInSlot(StoryTest::SaveSlot, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryComicContentTest, "TypicalShooter.Story.Comic.Content", ShootingTest::Flags)
bool FStoryComicContentTest::RunTest(const FString& Parameters)
{
	TArray<const UStoryComic*> Comics;
	for (const TSoftObjectPtr<UStoryComic>& Comic : GetDefault<UStorySettings>()->Comics)
	{
		Comics.Add(Comic.LoadSynchronous());
	}
	TestTrue(TEXT("The story has comics"), Comics.Num() > 0);
	for (const FString& Problem : StoryComics::Validate(Comics))
	{
		AddError(Problem);
	}
	return true;
}

#endif
