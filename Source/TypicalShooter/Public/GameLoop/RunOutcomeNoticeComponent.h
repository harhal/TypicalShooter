// Tells a player controller's owner the run's outcome (GameLoop R14, R15): the server notifies every controller, the
// owning machine shows the run's end screen (SRunEndScreen) over its viewport until the travel to the lobby.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameLoop/RunSession.h"
#include "RunOutcomeNoticeComponent.generated.h"

class SWidget;

UCLASS(ClassGroup = (GameLoop), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API URunOutcomeNoticeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URunOutcomeNoticeComponent();

	/** Server: sends the outcome to the owning machine. */
	void NotifyOutcome(ERunOutcome Outcome);

	/** The outcome this machine was told; None before. */
	ERunOutcome GetOutcome() const { return Outcome; }
	bool IsScreenShown() const { return Screen.IsValid(); }

	static URunOutcomeNoticeComponent* Find(const AActor* Controller);

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION(Client, Reliable)
	void ClientShowOutcome(ERunOutcome InOutcome);

	void ShowScreen();
	void HideScreen();

	ERunOutcome Outcome = ERunOutcome::None;
	TSharedPtr<SWidget> Screen;
};
