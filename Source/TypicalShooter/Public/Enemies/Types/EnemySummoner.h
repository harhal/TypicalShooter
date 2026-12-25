// The summoner enemy (enemy tactics R18): far behind (the cover role, in cover), no gun, a head and no core. With the
// attack token it stands and holds a ritual for RitualTime - a telegraph and a circle on the floor every client sees; a
// stop (stagger, combat left, death) breaks it. Completed, SummonCount minions (MinionClass) appear around it at its
// level, never more than MaxMinions of its own alive. Minions live on after the summoner; whoever counts the summoner (a
// wave, an arena) counts them too (GetSummonedDelegate).

#pragma once

#include "Enemies/EnemyCharacter.h"
#include "EnemySummoner.generated.h"

class AEnemyHazardZone;
class UEnemyTelegraphComponent;
class USummonerBodyComponent;
enum class EEnemyTelegraphKind : uint8;
enum class ESummonerBodyState : uint8;

UCLASS()
class TYPICALSHOOTER_API AEnemySummoner : public AEnemyCharacter
{
	GENERATED_BODY()

public:
	AEnemySummoner();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Summoner")
	TSubclassOf<AEnemyCharacter> MinionClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Summoner", meta = (ClampMin = "1"))
	int32 SummonCount = 0;

	/** Its own minions alive at once, at most. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Summoner", meta = (ClampMin = "1"))
	int32 MaxMinions = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Summoner", meta = (ClampMin = "0.1"))
	float RitualTime = 0.f;

	/** Seconds from the end of a ritual (done or broken) to the next one. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Summoner", meta = (ClampMin = "0"))
	float RitualCooldown = 0.f;

	/** Minions appear within this distance of it; the ritual circle has this radius. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Summoner", meta = (ClampMin = "0", Units = "cm"))
	float SummonRadius = 0.f;

	/** They appear on a ring at this share of SummonRadius, spread evenly. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Summoner", meta = (ClampMin = "0", ClampMax = "1"))
	float RingShare = 0.f;

	/** The ritual's circle on the floor: a zone that only marks. */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Summoner")
	TSubclassOf<AEnemyHazardZone> CircleClass;

	/** It summons only against a target this close. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Summoner", meta = (ClampMin = "0", Units = "cm"))
	float SummonRange = 0.f;

	UFUNCTION(BlueprintPure, Category = "Enemy|Summoner")
	bool IsInRitual() const { return bRitual; }

	UFUNCTION(BlueprintPure, Category = "Enemy|Summoner")
	int32 GetAliveMinions() const;

	UEnemyTelegraphComponent* GetTelegraph() const { return Telegraph; }
	USummonerBodyComponent* GetBody() const { return Body; }
	AEnemyHazardZone* GetRitualCircle() const { return Circle.Get(); }

	/** A target in SummonRange and room for another minion. */
	virtual bool CanAttack(const AActor* Target) const override;
	virtual void UpdateAttack(const AActor* Target, bool bMayAttack) override;
	virtual void StopAttack() override;
	virtual bool IsAttackLocked() const override { return bRitual; }
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	void StartRitual();
	void EndRitual(ESummonerBodyState Outcome);
	void UpdateBody();
	void HandleTelegraphFinished(EEnemyTelegraphKind Kind);
	void Summon();
	AEnemyCharacter* SummonOne(int32 Index, int32 Count);

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Summoner")
	TObjectPtr<UEnemyTelegraphComponent> Telegraph;

	/** What its look follows (summoner body R8, R11). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Summoner", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USummonerBodyComponent> Body;

	TArray<TWeakObjectPtr<AEnemyCharacter>> Minions;
	TWeakObjectPtr<AEnemyHazardZone> Circle;
	bool bRitual = false;
	/** How the last ritual ended, for the body; a stagger forgets it. */
	ESummonerBodyState RitualOutcome{};
	double NextRitualTime = 0.0;
};
