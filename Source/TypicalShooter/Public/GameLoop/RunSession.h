// The run's session on the server (GameLoop R12, R14, R15): while a run is on, the players are mortal; all of them
// dead = the run is lost (the overtime clause takes effect), the last level left = the run is won (the contract's terms change).

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "RunSession.generated.h"

class UPlayerLifeComponent;
class URunOutcomeNoticeComponent;
class UStoryChapter;

UENUM(BlueprintType)
enum class ERunOutcome : uint8
{
	None,
	/** The last level left: the contract's terms change. */
	Won,
	/** Every player died: the overtime clause takes effect. */
	Lost,
};

DECLARE_MULTICAST_DELEGATE_OneParam(FRunOutcomeDelegate, ERunOutcome);

UCLASS()
class TYPICALSHOOTER_API URunSession : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Server: a run starts in this world; every player (now and later) becomes mortal. */
	void BeginRun();
	bool IsRunActive() const { return bRunActive; }

	/** Server: the players came to a new level (the first one of a run included). */
	void BeginLevel() { LevelBegunDelegate.Broadcast(); }
	/** Fires on the server; what is given once a level comes back (ItemUpgrades R25). */
	FSimpleMulticastDelegate& GetLevelBegunDelegate() { return LevelBegunDelegate; }

	/** Server, before the run's first level: the chapter the host's story is at (ChapterEnding R6). */
	void PickChapter(TConstArrayView<TObjectPtr<const UStoryChapter>> Chapters);
	/** The run's chapter; nullptr on clients and in a run without chapters. */
	const UStoryChapter* GetChapter() const { return Chapter; }

	/** Server: the players left the last level. */
	void WinRun();

	ERunOutcome GetOutcome() const { return Outcome; }
	/** Fires once, when the outcome is decided. */
	FRunOutcomeDelegate& GetOutcomeDelegate() { return OutcomeDelegate; }

	/** The run's end brings the players to the lobby (UGameLoopSettings::LobbyMap is set). */
	bool WillReturnToLobby() const;

	/** Tests: Travel is called with the lobby URL instead of the server travelling. */
	void SetTravelOverride(TFunction<void(const FString&)> Travel) { TravelOverride = MoveTemp(Travel); }

	/** Server: the player of Notice read or skipped the ending's comic, or left; after the last one all go to the lobby
	 *  (ChapterEnding R11). */
	void FinishComic(const URunOutcomeNoticeComponent& Notice);

	/** The pawns of the players still alive, in joining order. */
	TArray<AActor*> GetAlivePlayers() const;

	/** Server: a player's life component began play (UPlayerLifeComponent). */
	void RegisterLife(UPlayerLifeComponent& Life);

	static URunSession* Get(const UObject* WorldContext);

	/** Cvar TypicalShooter.GameLoop.PlayersMortal: 0 keeps the players immortal in a run (tests, debugging). */
	static bool ArePlayersMortal();
	static void SetPlayersMortal(bool bMortal);

private:
	void OnPlayerDied(UPlayerLifeComponent& Life);
	bool AreAllPlayersDead() const;
	/** The dead players watch someone still alive (GameLoop R13). */
	void UpdateSpectators() const;
	void Decide(ERunOutcome InOutcome);
	/** Every player: the outcome and the story event it stands for; whether they now read its comic. */
	bool TellPlayers(FGameplayTag Event);
	void SetPlayersMortalNow(bool bMortal) const;
	void ReturnToLobby();

	UPROPERTY(Transient)
	TObjectPtr<const UStoryChapter> Chapter;

	TArray<TWeakObjectPtr<UPlayerLifeComponent>> Lives;
	bool bRunActive = false;
	ERunOutcome Outcome = ERunOutcome::None;
	FRunOutcomeDelegate OutcomeDelegate;
	FSimpleMulticastDelegate LevelBegunDelegate;
	TFunction<void(const FString&)> TravelOverride;
	/** Whose comic is not over yet. */
	TArray<TWeakObjectPtr<const URunOutcomeNoticeComponent>> Readers;
	FTimerHandle ReturnTimer;
};
