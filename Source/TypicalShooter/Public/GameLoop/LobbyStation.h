// A lobby station (GameLoop R3): the meta shop, the wardrobe, an NPC, the document archive, the contracts board. A grey
// box the player interacts with (E / X, the interaction list); interacting opens the station's screen on the
// player's own machine (ULobbyStationScreenComponent). The kind gives the list row's action and the default name.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractionComponent.h"
#include "LobbyStation.generated.h"

class USphereComponent;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class ELobbyStationKind : uint8
{
	MetaShop,
	Wardrobe,
	Npc,
	Archive,
	Contracts,
};

namespace LobbyStations
{
	/** TRADE / CUSTOMIZE / TALK / READ / REVIEW. */
	TYPICALSHOOTER_API EInteractionType GetInteractionType(ELobbyStationKind Kind);
	/** "Meta shop", "Wardrobe", "Colleague", "Archive", "Contracts". */
	TYPICALSHOOTER_API FText GetDefaultName(ELobbyStationKind Kind);
}

UCLASS()
class TYPICALSHOOTER_API ALobbyStation : public AActor, public IPlayerInteractive
{
	GENERATED_BODY()

public:
	ALobbyStation();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lobby")
	ELobbyStationKind Kind = ELobbyStationKind::MetaShop;

	/** Shown in the interaction list and as the screen's title; empty = the kind's default name. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lobby")
	FText DisplayName;

	FText GetDisplayName() const;

	/** How far from the station its screen stays open: the interaction sphere + a tolerance. */
	float GetReach() const;

	UPROPERTY(EditAnywhere, Category = "Lobby")
	float ReachTolerance = 100.f;

	// IPlayerInteractive
	virtual EInteractionType GetInteractionType_Implementation() const override;
	virtual void Interact_Implementation(EInteractionType InteractionType) override;
	virtual FText GetInteractionName_Implementation() const override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Lobby")
	TObjectPtr<UStaticMeshComponent> Body;

	/** Where the player's interaction overlap finds the station. */
	UPROPERTY(VisibleAnywhere, Category = "Lobby")
	TObjectPtr<USphereComponent> InteractionSphere;
};
