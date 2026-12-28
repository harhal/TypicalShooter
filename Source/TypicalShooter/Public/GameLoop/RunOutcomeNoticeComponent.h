// Tells a player controller's owner the run's outcome (GameLoop R14, R15): the server notifies every controller, the
// owning machine shows the run's end screen (SRunEndScreen) over its viewport until the travel to the lobby. A won run ends a
// chapter (ChapterEnding R8-R12): the player's own save gets its story event, the event's comic replaces the end screen.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "GameLoop/RunSession.h"
#include "RunOutcomeNoticeComponent.generated.h"

class SWidget;

UCLASS(ClassGroup = (GameLoop), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API URunOutcomeNoticeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URunOutcomeNoticeComponent();

	/** Server: sends the outcome to the owning machine; Event = what happened in the story, if anything, bComic = its comic
	 *  is shown and URunSession::FinishComic waits for it. */
	void NotifyOutcome(ERunOutcome Outcome, FGameplayTag Event, bool bComic);

	/** The outcome this machine was told; None before. */
	ERunOutcome GetOutcome() const { return Outcome; }
	bool IsScreenShown() const { return Screen.IsValid(); }

	static URunOutcomeNoticeComponent* Find(const AActor* Controller);

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION(Client, Reliable)
	void ClientShowOutcome(ERunOutcome InOutcome, FGameplayTag Event, bool bComic);
	UFUNCTION(Server, Reliable)
	void ServerFinishComic();

	/** Whether the comic plays; the server is told when it is over. */
	bool PlayComic(FGameplayTag Event);

	void ShowScreen();
	void HideScreen();

	ERunOutcome Outcome = ERunOutcome::None;
	TSharedPtr<SWidget> Screen;
};
