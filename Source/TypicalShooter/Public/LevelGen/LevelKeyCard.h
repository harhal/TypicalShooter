// The key card of a level (BossArena R8, R9, R11): the team's shared key to its exits, not an inventory item. It is there from
// the level's start, unseen while it awaits its source (the won boss fight); then it lies there until any player takes it, and
// from then on it powers what is linked to it. The actor stays, so the card cannot be lost, and goes with its level. Its look
// is its blueprint's.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractionComponent.h"
#include "LevelKeyCard.generated.h"

class ULevelStateComponent;
class USphereComponent;

UENUM(BlueprintType)
enum class ELevelKeyCardState : uint8
{
	/** Its source does not power it yet. */
	Absent,
	Lying,
	/** The team's until the level's end. */
	Taken,
};

UCLASS(Abstract, Blueprintable)
class TYPICALSHOOTER_API ALevelKeyCard : public AActor, public IPlayerInteractive
{
	GENERATED_BODY()

public:
	ALevelKeyCard();

	/** In the interaction list. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Key card")
	FText DisplayName;

	/** On every machine. */
	UFUNCTION(BlueprintPure, Category = "Key card")
	ELevelKeyCardState GetCardState() const;
	bool IsTaken() const { return GetCardState() == ELevelKeyCardState::Taken; }

	/** Awaits what the card is the reward of; powers what is linked to it once taken. Both replicate. */
	ULevelStateComponent* GetStates() const { return States; }

	/** Every machine: absent, lying or taken now. bInstant: the player just came, show it so without an animation. Without a graph only a lying one is seen. */
	UFUNCTION(BlueprintNativeEvent, Category = "Key card")
	void OnCardStateChanged(ELevelKeyCardState NewState, bool bInstant);

	virtual EInteractionType GetInteractionType_Implementation() const override { return EInteractionType::PickUp; }
	/** Server: the team has the card, if it lies here. */
	virtual void Interact_Implementation(EInteractionType InteractionType) override;
	virtual FText GetInteractionName_Implementation() const override { return DisplayName; }

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type Reason) override;

private:
	void ShowState(bool bInstant);

	/** Reach of the interaction (PlayerInteraction channel); on only while it lies. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Key card", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USphereComponent> InteractionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Key card", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<ULevelStateComponent> States;

	/** What the blueprint was told last. */
	ELevelKeyCardState ShownState = ELevelKeyCardState::Absent;
};
