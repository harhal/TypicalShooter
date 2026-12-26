// The buffer enemy (enemy tactics R17, R25): far behind (the cover role, in cover), no gun, never takes the attack token. Its
// link - a beam that makes one ally invulnerable - is an ability (UEnemyLinkAbility) its behaviour tree holds while it moves;
// this class carries what every client sees of it and the emitter (its core), a hit on which breaks the link.

#pragma once

#include "Enemies/EnemyCharacter.h"
#include "EnemyBuffer.generated.h"

class UBufferBodyComponent;
class UEnemyBeamComponent;
class UEnemyLinkAbility;
class UEnemyTelegraphComponent;
class UEnemyWeakSpotComponent;

UCLASS()
class TYPICALSHOOTER_API AEnemyBuffer : public AEnemyCharacter
{
	GENERATED_BODY()

public:
	AEnemyBuffer();

	UFUNCTION(BlueprintPure, Category = "Enemy|Buffer")
	AEnemyCharacter* GetLinkedAlly() const;

	UEnemyTelegraphComponent* GetTelegraph() const { return Telegraph; }
	UEnemyBeamComponent* GetBeam() const { return Beam; }
	UEnemyWeakSpotComponent* GetEmitter() const { return Emitter; }
	UBufferBodyComponent* GetBody() const { return Body; }

	virtual void ReactToWeakSpotHit(const UEnemyWeakSpotComponent& Spot, const FVector& Location) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UEnemyLinkAbility* FindLink() const;
	void UpdateBody() const;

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
};
