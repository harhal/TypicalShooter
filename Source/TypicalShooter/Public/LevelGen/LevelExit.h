// Exit of a generated level (LevelGeneration R16): a door in an exit gate leading to the level of NextParams. Using a ready
// exit (TileStates R16, server) fires the used delegate; the builder rebuilds. Its door, sign, holograms, lamps and texts are
// its blueprint's (BP_GreyRoom_Exit, NoConstantsInCode R7h); where it leads and who may use it stay here.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Tiles/LevelTileActor.h"
#include "InteractionComponent.h"
#include "LevelGen/LevelParams.h"
#include "LevelGen/LevelReward.h"
#include "LevelExit.generated.h"

class ULevelStateComponent;
class USphereComponent;
class UTexture2D;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnLevelExitUsed, const class ALevelExit*);

UCLASS()
class TYPICALSHOOTER_API ALevelExit : public ALevelTileActor, public IPlayerInteractive
{
	GENERATED_BODY()

public:
	ALevelExit();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Destination in a run; {0} = the biome, {1} = the number of its level, {2} = the levels of the run. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exit|Texts")
	FText RunDestinationFormat;

	/** Name in the interaction list with a reward; {0} = the destination, {1} = the reward. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exit|Texts")
	FText RewardNameFormat;

	/** The same while the team has no key card (BossArena R12); {0} = the name. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exit|Texts")
	FText NeedsKeyCardNameFormat;

	/** Destination of an exit ending the run, in the interaction list. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exit|Texts")
	FText RunCompleteName;

	/** The same on the sign. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exit|Texts")
	FText RunCompleteSign;

	/** Sign without a reward; {0} = the destination, {1} = the state. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exit|Texts")
	FText SignFormat;

	/** Sign with a reward; {0} = the destination, {1} = the reward, {2} = the state. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exit|Texts")
	FText RewardSignFormat;

	/** State on the sign. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exit|Texts")
	FText ReadySign;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exit|Texts")
	FText SealedSign;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exit|Texts")
	FText NeedsKeyCardSign;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exit|Texts")
	FText BrokenSign;

	/** Server. */
	void SetNextParams(const FLevelParams& Params);
	const FLevelParams& GetNextParams() const { return NextParams; }

	/** The container a boss's reward lies in (BiomeSettings R17). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exit")
	TSoftClassPtr<AItemsContainer> RewardContainerClass;

	/** Where the reward stands, in the exit's frame (-X = the player's side): beside the door. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exit")
	FVector RewardOffset = FVector::ZeroVector;

	/** Server: the boss is beaten - gives the reward's container out. */
	AItemsContainer* GiveReward(const FLevelRewardSettings& Settings);

	/** Ready: can be used. */
	UFUNCTION(BlueprintPure, Category = "Exit")
	bool IsOpen() const;

	/** Used, but its cab waits for every player to step in (LevelGenerationRules A4c). */
	UFUNCTION(BlueprintPure, Category = "Exit")
	bool IsWaiting() const { return bWaiting; }
	/** Server (replicated). */
	void SetWaiting(bool bInWaiting);

	FOnLevelExitUsed& GetUsedDelegate() { return Used; }

	/** Ready without a source; in a level the key card powers it (BossArena R12), a fight in its room seals it (TileStates R16-R18, R22). */
	ULevelStateComponent* GetStates() const { return States; }

	UFUNCTION(BlueprintPure, Category = "Exit")
	ETileState GetTileState() const;

	/** Destination, reward and state, by the texts above. */
	UFUNCTION(BlueprintPure, Category = "Exit")
	FText GetSignText() const;

	/** The next level's reward icon; none = no hologram (R16). */
	UFUNCTION(BlueprintPure, Category = "Exit")
	UTexture2D* GetRewardIcon() const { return NextParams.RewardIcon; }

	/** The destination biome's icon; none at the run's end (BiomeSettings R2). */
	UFUNCTION(BlueprintPure, Category = "Exit")
	UTexture2D* GetBiomeIcon() const;

	/** Server: leads the players out now. Returns whether it did: only a ready exit does. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Exit")
	bool RequestUse();

	/** Server: a player used a ready exit. Without a graph of its own it leads out at once (RequestUse). */
	UFUNCTION(BlueprintNativeEvent, Category = "Exit")
	void OnUsed();

	/** Every machine: where it leads is known or changed. */
	UFUNCTION(BlueprintNativeEvent, Category = "Exit")
	void OnDestinationChanged();

	/** Every machine: ready, sealed, without power or broken now. bInstant: it just appeared, show it so without an animation. */
	UFUNCTION(BlueprintNativeEvent, Category = "Exit")
	void OnTileStateChanged(ETileState NewState, bool bInstant);

	/** Every machine: it began or stopped waiting for the players to step in. */
	UFUNCTION(BlueprintNativeEvent, Category = "Exit")
	void OnWaitingChanged(bool bNowWaiting, bool bInstant);

	virtual EInteractionType GetInteractionType_Implementation() const override { return EInteractionType::Enter; }
	/** Server: a ready exit is used; another does nothing. */
	virtual void Interact_Implementation(EInteractionType InteractionType) override;
	/** "<biome> · <reward>", with the state unless ready. */
	virtual FText GetInteractionName_Implementation() const override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void OnRep_Waiting();
	UFUNCTION()
	void OnRep_NextParams();
	void OnStateChanged();
	/** The state lamps of its blueprint. */
	void UpdateLamps();
	/** "<biome>" or "<biome> · N / M" in a run; RunComplete for an exit ending the run (Run R4). */
	FText GetDestination(const FText& RunComplete) const;
	const FText& GetStateSign() const;

	/** Reach of the interaction (PlayerInteraction channel), on the inner side (-X). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Exit", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USphereComponent> InteractionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Exit", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<ULevelStateComponent> States;

	UPROPERTY(ReplicatedUsing = OnRep_NextParams)
	FLevelParams NextParams;

	UPROPERTY(ReplicatedUsing = OnRep_Waiting)
	bool bWaiting = false;

	FOnLevelExitUsed Used;
};
