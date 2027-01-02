// The place of the key card on a boss's body (BossArena R7a-R7c): a component on a bone of his blueprint, +X the way the card faces.
// On the server it tells when the body lets the card go: some time after his death, or at once if he is gone without one.

#pragma once

#include "Components/SceneComponent.h"
#include "Engine/TimerHandle.h"
#include "KeyCardMountComponent.generated.h"

class AEnemyCharacter;

DECLARE_MULTICAST_DELEGATE(FKeyCardLetGo);

UCLASS(ClassGroup = (Enemies), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UKeyCardMountComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	/** From the moment the dead boss is down until the card comes off: when what tears it off happens in his death. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Key card", meta = (ClampMin = 0, Units = "s"))
	float ComesOffAfter = 0.f;

	/** Where the card falls, from where the boss stood, in his own axes; clear of his remains. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Key card", meta = (Units = "cm"))
	FVector2D FallsTo = FVector2D::ZeroVector;

	/** FallsTo in the world, at the height of the boss's middle. */
	FVector GetFallPlace() const;

	/** Server: what is left of the boss lies there. */
	TArray<FVector> FindRemainsPlaces() const;

	/** Server: the card comes off. Said again when the remains lie there: they may have come over the card. */
	FKeyCardLetGo& GetLetGoDelegate() { return LetGo; }

	/** The mount in Class's blueprint; null without one. */
	static const UKeyCardMountComponent* FindIn(TSubclassOf<AActor> Class);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type Reason) override;

private:
	void HandleDied(AEnemyCharacter* Boss);

	UFUNCTION()
	void HandleDown(bool bInstant);

	UFUNCTION()
	void HandleRemainsLeft();

	void ComeOff();

	FKeyCardLetGo LetGo;
	FTimerHandle Timer;
	bool bCameOff = false;
};
