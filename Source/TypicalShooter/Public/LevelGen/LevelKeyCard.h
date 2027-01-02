// The key card of a level (BossArena R7a-R8, R11): the team's shared key to its exits, not an inventory item. It comes with the boss
// and hangs on his body, seen and out of reach; he dies and it falls on the floor beside him, where any player takes it, and from
// then on it powers what is linked to it. The actor stays, so the card cannot be lost, and goes with its level.

#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "GameFramework/Actor.h"
#include "InteractionComponent.h"
#include "LevelGen/KeyCardLanding.h"
#include "Materialization/MaterializationComponent.h"
#include "LevelKeyCard.generated.h"

class UKeyCardMountComponent;
class ULevelStateComponent;
class USphereComponent;

UENUM(BlueprintType)
enum class ELevelKeyCardState : uint8
{
	OnBoss,
	Falling,
	Lying,
	/** The team's until the level's end. */
	Taken,
};

/** What every machine knows of the card; while it is on the boss its place is his. */
USTRUCT()
struct FLevelKeyCardPlace
{
	GENERATED_BODY()

	UPROPERTY()
	ELevelKeyCardState State = ELevelKeyCardState::OnBoss;

	/** Where it lies or falls to. */
	UPROPERTY()
	FVector_NetQuantize10 Floor = FVector::ZeroVector;

	UPROPERTY()
	float Yaw = 0.f;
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

	/** How it lies, from the place on the floor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Key card|Fall")
	FTransform LyingPose;

	/** 0: it is on the floor at once. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Key card|Fall", meta = (ClampMin = 0, Units = "s"))
	float FallTime = 0.f;

	/** How high the fall bends over the straight way. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Key card|Fall", meta = (ClampMin = 0, Units = "cm"))
	float FallArc = 0.f;

	/** Full turns on the way. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Key card|Fall", meta = (ClampMin = 0))
	int32 FallTurns = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Key card|Fall")
	FKeyCardLandingSettings Landing;

	/** On every machine. */
	UFUNCTION(BlueprintPure, Category = "Key card")
	ELevelKeyCardState GetCardState() const { return Place.State; }
	bool IsTaken() const { return Place.State == ELevelKeyCardState::Taken; }

	/** Powers what is linked to it once taken; replicates. */
	ULevelStateComponent* GetStates() const { return States; }

	/** Server: the boss with Mount wears it until he lets it go; then it falls on the floor of InArena. */
	void HangOn(UKeyCardMountComponent& Mount, FKeyCardArena InArena);

	/** Server: it falls from where it is to Floor. */
	void Fall(const FVector& Floor, double Yaw);

	/** Server: the team has it, wherever it was. */
	void Take();

	/** Every machine, a new state. bInstant: the player just came, show it so without an animation. */
	UFUNCTION(BlueprintNativeEvent, Category = "Key card")
	void OnCardStateChanged(ELevelKeyCardState NewState, bool bInstant);

	virtual EInteractionType GetInteractionType_Implementation() const override { return EInteractionType::PickUp; }
	/** Server: the team has the card, if it lies here. */
	virtual void Interact_Implementation(EInteractionType InteractionType) override;
	virtual FText GetInteractionName_Implementation() const override { return DisplayName; }

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void OnRep_AttachmentReplication() override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type Reason) override;

private:
	void SetPlace(const FLevelKeyCardPlace& InPlace);
	/** The boss let it go, or his remains lie there. */
	void HandleLetGo();
	FVector FindFloor() const;
	/** What may lie over it: the boss's remains and every heap of scrap. */
	TArray<FVector> FindHeaps() const;
	void Land();

	void ShowState(bool bInstant);
	void StartFall();
	FTransform GetLyingTransform() const;
	/** On a boss it is seen with his body only. */
	void RefreshVisibility();
	void FollowAppearance();

	UFUNCTION()
	void HandleBossStartsToAppear(EMaterializationPass Pass, float Elapsed);

	UFUNCTION()
	void HandleBossAppeared(EMaterializationPass Pass);

	UFUNCTION()
	void OnRep_Place();

	UPROPERTY(ReplicatedUsing = OnRep_Place)
	FLevelKeyCardPlace Place;

	/** Reach of the interaction (PlayerInteraction channel); on only while it lies. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Key card", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USphereComponent> InteractionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Key card", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<ULevelStateComponent> States;

	/** Server. */
	TWeakObjectPtr<const UKeyCardMountComponent> Mount;
	FKeyCardArena Arena;
	FTimerHandle LandTimer;

	/** This machine's fall: where it began, seconds since. */
	FTransform FallsFrom;
	float FallElapsed = 0.f;
};
