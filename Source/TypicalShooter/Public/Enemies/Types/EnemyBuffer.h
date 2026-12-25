// The buffer enemy (enemy tactics R17, R25): far behind (the cover role, in cover), no gun, never takes the attack token.
// It holds a beam link with one ally in LinkRadius and in sight - the one holding the attack token, else the one closest
// to the target (EnemyBufferLink::Choose). The linked ally takes LinkDamageScale of incoming damage (and LinkEffect, if
// set). The link breaks when cover cuts the line between them, the emitter (its core) is hit or the buffer is stopped
// (stagger, combat left, death); a new link only after RelinkCooldown.

#pragma once

#include "Enemies/EnemyCharacter.h"
#include "ActiveGameplayEffectHandle.h"
#include "EnemyBuffer.generated.h"

class UBufferBodyComponent;
class UEnemyBeamComponent;
class UEnemyTelegraphComponent;
class UEnemyWeakSpotComponent;
class UGameplayEffect;

UCLASS()
class TYPICALSHOOTER_API AEnemyBuffer : public AEnemyCharacter
{
	GENERATED_BODY()

public:
	AEnemyBuffer();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Buffer", meta = (ClampMin = "0", Units = "cm"))
	float LinkRadius = 0.f;

	/** The linked ally takes this share of incoming damage. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Buffer", meta = (ClampMin = "0", ClampMax = "1"))
	float LinkDamageScale = 0.f;

	/** Also applied to the linked ally while the link holds (removed with it); none by default. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Buffer")
	TSubclassOf<UGameplayEffect> LinkEffect;

	/** The link is looked at this often, seconds. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Buffer", meta = (ClampMin = "0"))
	float LinkCheckInterval = 0.f;

	/** After a broken link, seconds before the next one. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Buffer", meta = (ClampMin = "0"))
	float RelinkCooldown = 0.f;

	UFUNCTION(BlueprintPure, Category = "Enemy|Buffer")
	AEnemyCharacter* GetLinkedAlly() const { return LinkedAlly.Get(); }

	UEnemyTelegraphComponent* GetTelegraph() const { return Telegraph; }
	UEnemyBeamComponent* GetBeam() const { return Beam; }
	UEnemyWeakSpotComponent* GetEmitter() const { return Emitter; }
	UBufferBodyComponent* GetBody() const { return Body; }

	/** The link is no attack: it never asks for the token. */
	virtual bool CanAttack(const AActor* Target) const override { return false; }
	virtual void UpdateAttack(const AActor* Target, bool bMayAttack) override;
	virtual void StopAttack() override;
	virtual void ReactToWeakSpotHit(const UEnemyWeakSpotComponent& Spot, const FVector& Location) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void UpdateLink(double Now);
	AEnemyCharacter* ChooseAlly() const;
	bool CanReach(const AEnemyCharacter& Ally) const;
	void Link(AEnemyCharacter& Ally);
	void Unlink();
	void BreakLink();
	void UpdateBody(double Now) const;

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Buffer")
	TObjectPtr<UEnemyTelegraphComponent> Telegraph;

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Buffer")
	TObjectPtr<UEnemyBeamComponent> Beam;

	/** Its core weak spot (R25): a hit breaks the link. */
	UPROPERTY(VisibleAnywhere, Category = "Enemy|Buffer")
	TObjectPtr<UEnemyWeakSpotComponent> Emitter;

	/** Tells the animation blueprint the hits and the body's reactions (Docs/Features/BufferBody.md). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Buffer", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBufferBodyComponent> Body;

	TWeakObjectPtr<AEnemyCharacter> LinkedAlly;
	TWeakObjectPtr<const AActor> AttackTarget;
	FActiveGameplayEffectHandle LinkEffectHandle;
	double NextLinkTime = 0.0;
	double NextCheckTime = 0.0;
};
