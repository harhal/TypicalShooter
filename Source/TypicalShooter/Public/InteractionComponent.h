// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Interaction/InteractionSelection.h"
#include "InteractionComponent.generated.h"

/** What E does to an interactive actor; shown in the interaction list (Interaction R9). Append only: blueprints store it. */
UENUM()
enum EInteractionType
{
	None,
	Open,
	Trade,
	Press,
	/** Put an item in (a mechanism's soul); shown as POWER. */
	Insert,
	Enter,
	/** Lobby stations (GameLoop R3). */
	Customize,
	Talk,
	Read,
	Review,
	/** Pick up what is no item (the key card, BossArena R8). */
	PickUp,
	/** Put what is in the hands into it (NeoPlasma R16). */
	PutIn
};

UINTERFACE(Blueprintable, BlueprintType)
class UPlayerInteractive : public UInterface
{
	GENERATED_BODY()
};

/** What a list row says about the actor besides its name. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FInteractionDetail
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Interaction")
	FText Text;

	/** Of the row; used only with a Text. */
	UPROPERTY(BlueprintReadWrite, Category = "Interaction")
	FLinearColor Color = FLinearColor::White;
};

class IPlayerInteractive
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	EInteractionType GetInteractionType() const;

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void Interact(EInteractionType InteractionType);

	/** Name shown in the interaction list; empty = the actor's name (UInteractionComponent::GetCandidateName). */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	FText GetInteractionName() const;
	virtual FText GetInteractionName_Implementation() const { return FText::GetEmpty(); }

	/** Written after the name; no text = nothing. */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	FInteractionDetail GetInteractionDetail() const;
	virtual FInteractionDetail GetInteractionDetail_Implementation() const { return FInteractionDetail(); }
};

/**
 * Finds interactive actors around the owner (async sphere overlap every tick) and keeps them as an ordered candidate
 * list with a selection (Docs/Features/Interaction.md, R1-R3).
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInteractionComponent();

	virtual void BeginPlay() override;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, BlueprintPure)
	void GetOverlapActors(TArray<AActor*>& OutOverlapActors);

	UFUNCTION(BlueprintCallable, BlueprintPure)
	static TScriptInterface<IPlayerInteractive> GetInteractionAPI(AActor* Actor);

	/** IPlayerInteractive::GetInteractionName, or the actor's name when that is empty; empty for no actor. */
	UFUNCTION(BlueprintCallable, BlueprintPure)
	static FText GetCandidateName(AActor* Actor);

	/** "OPEN", "TRADE", ... for a list row; empty for None. */
	static FText GetActionLabel(EInteractionType Type);

	/** List row text: "<action> · <name>", or the name alone without an action; the detail follows the name; empty for no actor. Full hands of Viewer only put in. */
	UFUNCTION(BlueprintCallable, BlueprintPure)
	static FText GetCandidateLabel(AActor* Actor, const AActor* Viewer = nullptr);

	/** Colour of the actor's row, if it has one of its own (FInteractionDetail). */
	static TOptional<FLinearColor> GetCandidateColor(AActor* Actor);

	/** Interactive actors in reach that the owner's hands can use now, best first (score from the owner's view point). */
	const TArray<TWeakObjectPtr<AActor>>& GetCandidates() const { return Selection.GetCandidates(); }

	/** INDEX_NONE when there are no candidates. */
	int32 GetSelectedIndex() const { return Selection.GetSelectedIndex(); }

	UFUNCTION(BlueprintCallable, BlueprintPure)
	AActor* GetSelectedCandidate() const;

	/** Moves the selection by Delta rows (negative = up), clamped; pins it to that actor while it stays in reach. */
	UFUNCTION(BlueprintCallable)
	void StepSelection(int32 Delta);

	/** Fires when the candidate order, the selection or what the owner's hands do to them changed. */
	DECLARE_MULTICAST_DELEGATE(FCandidatesChanged);
	FCandidatesChanged& GetCandidatesChangedDelegate() { return CandidatesChanged; }

	/** Overlap sphere radius; also normalizes the distance part of the candidate score. */
	UPROPERTY(EditAnywhere, Category = "Interaction")
	float TraceDistance = 0.f;

	/** Weight of camera distance / TraceDistance in the candidate score (lower score = earlier in the list). */
	UPROPERTY(EditAnywhere, Category = "Interaction")
	float DistanceWeight = 1.f;

	/** Weight of the angle from the view direction / 180 degrees in the candidate score. */
	UPROPERTY(EditAnywhere, Category = "Interaction")
	float AngleWeight = 1.f;

private:
	UPROPERTY(EditAnywhere)
	TEnumAsByte<ECollisionChannel> ItemTraceChannel = ECC_GameTraceChannel2;

	UPROPERTY()
	TArray<AActor*> OverlapActors;

	TInteractionSelection<TWeakObjectPtr<AActor>> Selection;
	FCandidatesChanged CandidatesChanged;
	bool bHandsFull = false;

	FTraceHandle TraceHandle = FTraceHandle();

	FOverlapDelegate OnUpdateOverlapList = FOverlapDelegate::CreateUObject(this, &UInteractionComponent::UpdateOverlapList);
	void UpdateOverlapList(const FTraceHandle& CompleteTraceHandle, FOverlapDatum& OverlapDatum);

	/** Rebuilds the ordered candidates from OverlapActors and notifies when the order or the selection changed. */
	void RefreshCandidates();

	/** The owning player's camera, else the owner's eyes. */
	void GetViewPoint(FVector& OutLocation, FVector& OutDirection) const;
};
