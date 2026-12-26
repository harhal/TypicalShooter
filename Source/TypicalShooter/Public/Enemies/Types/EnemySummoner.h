// The summoner enemy (enemy tactics R18): far behind (the cover role, in cover), no gun, a head and no core. Its ritual is an
// ability (UEnemyRitualAbility) its behaviour tree uses; this class is its place in the group and what its body shows.
// Minions live on after the summoner; whoever counts the summoner (a wave, an arena) counts them too (GetSummonedDelegate).

#pragma once

#include "Enemies/EnemyCharacter.h"
#include "EnemySummoner.generated.h"

class UEnemyTelegraphComponent;
class USummonerBodyComponent;
enum class ESummonerBodyState : uint8;

UCLASS()
class TYPICALSHOOTER_API AEnemySummoner : public AEnemyCharacter
{
	GENERATED_BODY()

public:
	AEnemySummoner();

	UFUNCTION(BlueprintPure, Category = "Enemy|Summoner")
	bool IsInRitual() const;

	UEnemyTelegraphComponent* GetTelegraph() const { return Telegraph; }
	USummonerBodyComponent* GetBody() const { return Body; }

	virtual void Tick(float DeltaSeconds) override;

private:
	/** Server: the look follows the ritual, the stagger and the death. */
	void UpdateBody();

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Summoner")
	TObjectPtr<UEnemyTelegraphComponent> Telegraph;

	/** What its look follows (summoner body R8, R11). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Summoner", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USummonerBodyComponent> Body;

	bool bWasInRitual = false;
	/** How the last ritual ended, for the body; a stagger forgets it. */
	ESummonerBodyState RitualOutcome{};
};
