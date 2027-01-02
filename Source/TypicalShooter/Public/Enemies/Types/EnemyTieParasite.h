// The tie parasite (TieParasite R1-R9): a small robot scorpion that looks for an office worker, jumps on the neck and poses as a tie. The
// worker is only its transport: health, target, place in the wave and in the summoner's limit are the parasite's. What it does and when is its
// behaviour tree's; here is whom it is after and how it gets on a worker and off.

#pragma once

#include "Enemies/EnemyCharacter.h"
#include "OfficeWorkers/OfficeWorkerGait.h"
#include "EnemyTieParasite.generated.h"

class ALaidOffSign;
class AOfficeWorker;
struct FPush;
struct FShotDamage;
class UOfficeWorkerLayOffComponent;
class UTieHostComponent;
class UEnemyTelegraphComponent;
class UOfficeWorkerDriveComponent;
class UTieStingComponent;

/** What the worker it sits on goes through (TieParasite R4). */
UENUM(BlueprintType)
enum class ETieHostStage : uint8
{
	/** It sits on nobody. */
	None,
	Tired,
	Stimulated,
	/** The worker walks, the parasite stings. */
	Aggressive,
};

UCLASS()
class TYPICALSHOOTER_API AEnemyTieParasite : public AEnemyCharacter
{
	GENERATED_BODY()

public:
	AEnemyTieParasite(const FObjectInitializer& ObjectInitializer);

	/** Waves and the summoner: it comes on a worker of this class who is aggressive at once; none: it comes alone. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Tie|Comes On A Worker")
	TSubclassOf<AOfficeWorker> HostClass;

	/** Lights up where the worker it came on was, once they are gone: after the fight of the wave, or after Summoned Time. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Tie|Comes On A Worker")
	TSubclassOf<ALaidOffSign> LaidOffSign;

	/** A summoned worker is gone after so long. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Tie|Comes On A Worker", meta = (ClampMin = "0", Units = "s"))
	float SummonedTime = 0.f;

	/** It looks for a worker this far away; further ones do not count, it goes for the player. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Tie", meta = (ClampMin = "0", Units = "cm"))
	float SeekRange = 0.f;

	/** Where it sits, from the port of the worker's neck implant: X away from the neck, Z up. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Tie")
	FTransform HostOffset;

	/** A worker it has just got on is tired for so long ... */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Tie", meta = (ClampMin = "0", Units = "s"))
	float TiredTime = 0.f;

	/** ... then stimulated for so long: the time to knock it off. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Tie", meta = (ClampMin = "0", Units = "s"))
	float StimulationTime = 0.f;

	/** How the worker walks for it. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Tie")
	FOfficeWorkerGait HostGait;

	/** The worker stops before the player at this share of the strike's range. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Tie", meta = (ClampMin = "0", ClampMax = "1"))
	float HostStopShare = 0.f;

	/** So much damage to the worker knocks it off, at level 1: it grows with the level as its health does. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Tie", meta = (ClampMin = "0"))
	float KnockOffDamage = 0.f;

	UEnemyTelegraphComponent* GetTelegraph() const { return Telegraph; }
	UTieStingComponent* GetSting() const { return Sting; }

	/** On every machine: the worker it sits on. */
	UFUNCTION(BlueprintPure, Category = "Enemy|Tie")
	AOfficeWorker* GetHost() const { return Host; }

	/** On every machine: what the worker it sits on goes through. */
	UFUNCTION(BlueprintPure, Category = "Enemy|Tie")
	ETieHostStage GetHostStage() const { return HostStage; }

	/** Server: the aggressive worker walks up to Goal; before that it stands. */
	void DriveHostTo(const AActor& Goal);
	/** Server: the worker stands. */
	void StopHost();

	/** Loose: the nearest free worker, else the nearest player. On a worker: the player. */
	virtual AActor* ChooseTarget() const override;
	virtual void SkipTarget(const AActor& Unreachable) override;
	/** One who brings a worker comes in their circle. */
	virtual void AppearInCircle() override;
	virtual void ArriveSummoned() override;
	virtual void ArriveInWave(AEnemyWaveSpawner& Spawner) override;

	/** Nothing stands between the sting and Somebody. */
	bool CanSee(const AActor& Somebody) const;

	/** Where on Worker it sits. */
	FVector GetSeatOn(const AOfficeWorker& Worker) const;

	/** Server: sits down on Worker; false: it sits on somebody, or somebody sits there. */
	bool ClimbOn(AOfficeWorker& Worker);
	/** Server: off the worker, next to them. */
	void ClimbOff();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	/** On every machine: the worker it sits on got to Stage; None: it sits on nobody any more. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|Tie")
	void OnHostStage(ETieHostStage Stage);

private:
	void SetHostStage(ETieHostStage Stage);

	/** Server: the tie on an aggressive worker follows the player it sees. */
	void LookAround();

	/** The worker was hit by a player: enough of it throws the parasite down stunned. */
	void TakeForHost(const FShotDamage& Damage);

	/** The worker was pushed: they stand, so all of it turns into the parasite's stun. */
	void TakeForHost(const FPush& Push);

	void HandleStunned(float Duration);
	void HandleDied(AEnemyCharacter* Enemy) { ClimbOff(); }

	/** Server: brings the worker it comes on. */
	void BringHost();

	/** The worker is their own again. */
	void LetGo(AOfficeWorker& Worker);

	/** To a free side of who it sat on. */
	void LandBeside(const AActor& Left);

	/** Server: thrown down stunned, the worker leaves. */
	void LoseHost();

	UFUNCTION()
	void HandleHostGone(AActor* Gone, EEndPlayReason::Type Reason);

	UFUNCTION()
	void OnRep_Host();

	UFUNCTION()
	void OnRep_HostStage() { OnHostStage(HostStage); }

	UPROPERTY(ReplicatedUsing = OnRep_HostStage)
	ETieHostStage HostStage = ETieHostStage::None;

	/** Server: the stage goes on for so long already. */
	float StageElapsed = 0.f;

	UPROPERTY(ReplicatedUsing = OnRep_Host)
	TObjectPtr<AOfficeWorker> Host;

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Tie")
	TObjectPtr<UEnemyTelegraphComponent> Telegraph;

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Tie")
	TObjectPtr<UTieStingComponent> Sting;

	/** Server: its hold on the worker. */
	TWeakObjectPtr<UOfficeWorkerDriveComponent> Drive;

	/** Server: hears what reaches the worker. */
	TWeakObjectPtr<UTieHostComponent> Ears;

	/** Server: of the worker it came on, whoever sits there now. */
	TWeakObjectPtr<UOfficeWorkerLayOffComponent> LayOff;

	/** Server: the worker it brings appears in the circle. */
	bool bInCircle = false;

	/** Server: the worker has taken so much since it sat down. */
	float HostDamage = 0.f;
	TArray<TWeakObjectPtr<const AActor>> Skipped;
};
