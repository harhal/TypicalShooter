// The tie parasite (TieParasite R1-R9): a small robot scorpion that looks for an office worker, jumps on the neck and poses as a tie. The
// worker is only its transport: health, target, place in the wave and in the summoner's limit are the parasite's. What it does and when is its
// behaviour tree's; here is whom it is after and how it gets on a worker and off.

#pragma once

#include "Enemies/EnemyCharacter.h"
#include "EnemyTieParasite.generated.h"

class AOfficeWorker;
class UEnemyTelegraphComponent;
class UOfficeWorkerDriveComponent;
class UTieStingComponent;

UCLASS()
class TYPICALSHOOTER_API AEnemyTieParasite : public AEnemyCharacter
{
	GENERATED_BODY()

public:
	AEnemyTieParasite(const FObjectInitializer& ObjectInitializer);

	/** It looks for a worker this far away; further ones do not count, it goes for the player. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Tie", meta = (ClampMin = "0", Units = "cm"))
	float SeekRange = 0.f;

	/** Bone or socket of the worker's body it sits on. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Tie")
	FName HostSocket;

	/** Where it sits, from HostSocket. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Tie")
	FTransform HostOffset;

	UEnemyTelegraphComponent* GetTelegraph() const { return Telegraph; }
	UTieStingComponent* GetSting() const { return Sting; }

	/** On every machine: the worker it sits on. */
	UFUNCTION(BlueprintPure, Category = "Enemy|Tie")
	AOfficeWorker* GetHost() const { return Host; }

	/** Loose: the nearest free worker, else the nearest player. On a worker: the player. */
	virtual AActor* ChooseTarget() const override;
	virtual void SkipTarget(const AActor& Unreachable) override;

	/** Where on Worker it sits. */
	FVector GetSeatOn(const AOfficeWorker& Worker) const;

	/** Server: sits down on Worker; false: it sits on somebody, or somebody sits there. */
	bool ClimbOn(AOfficeWorker& Worker);
	/** Server: off the worker, next to them. */
	void ClimbOff();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	/** To a free side of who it sat on. */
	void LandBeside(const AActor& Left);

	UFUNCTION()
	void HandleHostGone(AActor* Gone, EEndPlayReason::Type Reason);

	UFUNCTION()
	void OnRep_Host();

	UPROPERTY(ReplicatedUsing = OnRep_Host)
	TObjectPtr<AOfficeWorker> Host;

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Tie")
	TObjectPtr<UEnemyTelegraphComponent> Telegraph;

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Tie")
	TObjectPtr<UTieStingComponent> Sting;

	/** Server: its hold on the worker. */
	TWeakObjectPtr<UOfficeWorkerDriveComponent> Drive;
	TArray<TWeakObjectPtr<const AActor>> Skipped;
};
