// The buffer's link (enemy tactics R17, enemy behaviour trees R13-R15): while in use it holds a beam link with one ally in
// LinkRadius and in sight - the one holding the attack token, else the one closest to the target (EnemyBufferLink::Choose),
// never another one that links. The linked ally has LinkEffect. An ally that is dead or away is let go and the next one
// is chosen; cover on the line breaks the use. It never ends by itself.

#pragma once

#include "ActiveGameplayEffectHandle.h"
#include "Enemies/Abilities/EnemyAbility.h"
#include "EnemyLinkAbility.generated.h"

UCLASS(Abstract)
class TYPICALSHOOTER_API UEnemyLinkAbility : public UEnemyAbility
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Link", meta = (ClampMin = "0", Units = "cm"))
	float LinkRadius = 0.f;

	/** The linked ally has it while the link holds. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Link")
	TSubclassOf<UGameplayEffect> LinkEffect;

	/** The link is looked at this often. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Link", meta = (ClampMin = "0", Units = "s"))
	float CheckInterval = 0.f;

	/** Look for an ally and keep the link until the use is broken. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Link")
	void HoldLink();

	UFUNCTION(BlueprintPure, Category = "Enemy|Link")
	AEnemyCharacter* GetLinkedAlly() const { return LinkedAlly.Get(); }

	/** Let the ally go at once: the enemy leaves the world. */
	void LetGo();

	/** Needs no target: without one it takes the ally closest to the enemy. */
	virtual bool CanReach(const AEnemyCharacter& Enemy, const AActor* InTarget) const override;
	virtual void TickUse(AEnemyCharacter& Enemy, float DeltaSeconds) override;
	/** Only a link that was there makes the next one wait. */
	virtual void ApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo) const override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void OnStarted(AEnemyCharacter& Enemy) override;
	virtual void OnEnded(AEnemyCharacter& Enemy, bool bBroken) override;

private:
	void UpdateLink(AEnemyCharacter& Enemy);
	AEnemyCharacter* ChooseAlly(const AEnemyCharacter& Enemy) const;
	bool IsNear(const AEnemyCharacter& Enemy, const AEnemyCharacter& Ally) const;
	void Link(AEnemyCharacter& Enemy, AEnemyCharacter& Ally);
	void Unlink(const AEnemyCharacter& Enemy);

	TWeakObjectPtr<AEnemyCharacter> LinkedAlly;
	FActiveGameplayEffectHandle LinkEffectHandle;
	double NextCheckTime = 0.0;
	bool bHolding = false;
	bool bLinkBroken = false;
};
