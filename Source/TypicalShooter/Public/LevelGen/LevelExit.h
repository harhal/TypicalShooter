// Exit of a generated level (LevelGeneration R16): a door in an exit gate leading to the level of NextParams. Using a ready
// exit (TileStates R16, server) fires the used delegate; the builder rebuilds.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Tiles/LevelTilePrefabActor.h"
#include "InteractionComponent.h"
#include "LevelGen/LevelParams.h"
#include "LevelGen/LevelReward.h"
#include "LevelExit.generated.h"

class UExitHologramComponent;
class ULevelStateComponent;
class UStateIndicatorComponent;
class UMaterialInterface;
class USphereComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnLevelExitUsed, const class ALevelExit*);

UCLASS()
class TYPICALSHOOTER_API ALevelExit : public ALevelTilePrefabActor, public IPlayerInteractive
{
	GENERATED_BODY()

public:
	ALevelExit();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Door size: fills the doorway of the exit gate piece. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exit")
	FVector2D DoorSize = FVector2D(200.f, 300.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exit")
	TSoftObjectPtr<UMaterialInterface> ClosedMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exit")
	TSoftObjectPtr<UMaterialInterface> OpenMaterial;

	/** Server. */
	void SetNextParams(const FLevelParams& Params);
	const FLevelParams& GetNextParams() const { return NextParams; }

	/** The container a boss's reward lies in (BiomeSettings R17). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exit")
	TSoftClassPtr<AItemsContainer> RewardContainerClass;

	/** Where the reward stands, in the exit's frame (-X = the player's side): beside the door. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exit")
	FVector RewardOffset = FVector(-250.f, 180.f, 0.f);

	/** Server: the boss is beaten - gives the reward's container out. */
	AItemsContainer* GiveReward(const FLevelRewardSettings& Settings);

	/** Ready: can be used. */
	UFUNCTION(BlueprintPure, Category = "Exit")
	bool IsOpen() const;

	/** Used, but its cab waits for every player to step in (LevelGenerationRules A4c). */
	bool IsWaiting() const { return bWaiting; }
	/** Server (replicated). */
	void SetWaiting(bool bInWaiting);

	FOnLevelExitUsed& GetUsedDelegate() { return Used; }

	/** Ready without a source; a bonus elevator's is powered by its beaten boss, a fight in its room seals it (TileStates R16-R18, R22). */
	ULevelStateComponent* GetStates() const { return States; }

	/** Sign over the door: destination and state, in the destination biome's colour (R16). */
	UTextRenderComponent* GetSign() const { return Sign; }

	/** Hologram with the reward icon over the sign (R16). */
	UExitHologramComponent* GetHologram() const { return Hologram; }

	/** The destination biome's icon beside the sign (BiomeSettings R2); hidden without one. */
	UExitHologramComponent* GetBiomeIcon() const { return BiomeIcon; }

	/** Lamp row on the inner side between the door and the sign (StateIndicators R6). */
	UStateIndicatorComponent* GetIndicator() const { return Lamps; }

	virtual EInteractionType GetInteractionType_Implementation() const override { return EInteractionType::Enter; }
	/** Server: a ready exit fires the used delegate; another does nothing. */
	virtual void Interact_Implementation(EInteractionType InteractionType) override;
	/** "<biome> · <reward>", with the state unless ready. */
	virtual FText GetInteractionName_Implementation() const override;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void OnRep_Waiting();
	UFUNCTION()
	void OnRep_NextParams();
	void UpdateSign();
	void UpdateDoor();

	UPROPERTY(VisibleAnywhere, Category = "Exit")
	TObjectPtr<UStaticMeshComponent> Door;

	/** Reach of the interaction (PlayerInteraction channel), on the inner side (-X). */
	UPROPERTY(VisibleAnywhere, Category = "Exit")
	TObjectPtr<USphereComponent> InteractionSphere;

	UPROPERTY(VisibleAnywhere, Category = "Exit")
	TObjectPtr<UTextRenderComponent> Sign;

	UPROPERTY(VisibleAnywhere, Category = "Exit")
	TObjectPtr<UExitHologramComponent> Hologram;

	UPROPERTY(VisibleAnywhere, Category = "Exit")
	TObjectPtr<UExitHologramComponent> BiomeIcon;

	UPROPERTY(VisibleAnywhere, Category = "Exit")
	TObjectPtr<UStateIndicatorComponent> Lamps;

	UPROPERTY(VisibleAnywhere, Category = "Exit")
	TObjectPtr<ULevelStateComponent> States;

	UPROPERTY(ReplicatedUsing = OnRep_NextParams)
	FLevelParams NextParams;

	UPROPERTY(ReplicatedUsing = OnRep_Waiting)
	bool bWaiting = false;

	FOnLevelExitUsed Used;
};
