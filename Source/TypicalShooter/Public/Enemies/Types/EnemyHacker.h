// The hacker enemy (enemy tactics R16, R25): mid range, takes cover like the shooter, no gun. With the attack token and
// the player in sight it stands and channels for ChannelTime - a visible beam to the player, who takes damage meanwhile.
// Completed, the channel debuffs the player: HackEffect if set, otherwise a random working receiver slot is disabled for
// HackDuration. Damage to the hacker during the channel (ChannelBreakDamage), the player out of sight longer than
// ChannelGraceTime, a hit on its antenna (core) or a stop (stagger, combat left, death) break the channel: no debuff.

#pragma once

#include "Enemies/EnemyCharacter.h"
#include "EnemyHacker.generated.h"

class UEnemyBeamComponent;
class UEnemyTelegraphComponent;
class UEnemyWeakSpotComponent;
class UGameplayEffect;
enum class EEnemyTelegraphKind : uint8;

UCLASS()
class TYPICALSHOOTER_API AEnemyHacker : public AEnemyCharacter
{
	GENERATED_BODY()

public:
	AEnemyHacker();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Hacker", meta = (ClampMin = "0", Units = "cm"))
	float ChannelRange = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Hacker", meta = (ClampMin = "0.1"))
	float ChannelTime = 0.f;

	/** Physical damage per second to the player while it channels, at level 1 (the enemy level scales it). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Hacker", meta = (ClampMin = "0"))
	float ChannelDamagePerSecond = 0.f;

	/** The channel's damage to the player is dealt in steps this many seconds apart. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Hacker", meta = (ClampMin = "0.05"))
	float DamageInterval = 0.f;

	/** Damage taken during one channel that breaks it, at level 1 (scaled like the enemy's health). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Hacker", meta = (ClampMin = "0"))
	float ChannelBreakDamage = 0.f;

	/** The player may be out of sight this long without breaking the channel, seconds. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Hacker", meta = (ClampMin = "0"))
	float ChannelGraceTime = 0.f;

	/** Seconds from the end of a channel (done or broken) to the next one. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Hacker", meta = (ClampMin = "0"))
	float ChannelCooldown = 0.f;

	/** Applied to the player when a channel completes; none = a random working receiver slot is disabled. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Hacker")
	TSubclassOf<UGameplayEffect> HackEffect;

	/** How long the default debuff disables a slot, seconds. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Hacker", meta = (ClampMin = "0"))
	float HackDuration = 0.f;

	UFUNCTION(BlueprintPure, Category = "Enemy|Hacker")
	bool IsChanneling() const { return bChanneling; }

	UEnemyTelegraphComponent* GetTelegraph() const { return Telegraph; }
	UEnemyBeamComponent* GetBeam() const { return Beam; }
	UEnemyWeakSpotComponent* GetAntenna() const { return Antenna; }

	/** In ChannelRange and in sight from its eyes. */
	virtual bool CanAttack(const AActor* Target) const override;
	virtual void UpdateAttack(const AActor* Target, bool bMayAttack) override;
	virtual void StopAttack() override;
	virtual bool IsAttackLocked() const override { return bChanneling; }
	virtual void ReactToWeakSpotHit(const UEnemyWeakSpotComponent& Spot, const FVector& Location) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	void StartChannel(const AActor& Target);
	void UpdateChannel(double Now);
	void BreakChannel();
	void EndChannel();
	void HandleTelegraphFinished(EEnemyTelegraphKind Kind);
	void Hack(AActor& Target) const;
	bool SeesTarget(const AActor& Target) const;
	float GetHealthNow() const;

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Hacker")
	TObjectPtr<UEnemyTelegraphComponent> Telegraph;

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Hacker")
	TObjectPtr<UEnemyBeamComponent> Beam;

	/** Its core weak spot (R25): a hit breaks the channel. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Hacker", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UEnemyWeakSpotComponent> Antenna;

	TWeakObjectPtr<AActor> ChannelTarget;
	bool bChanneling = false;
	float HealthAtStart = 0.f;
	double LastSeenTime = 0.0;
	double NextDamageTime = 0.0;
	double NextChannelTime = 0.0;
};
