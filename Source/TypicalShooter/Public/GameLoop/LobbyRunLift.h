// The lobby's run lift (GameLoop R8): a cab the players walk into. Once every player's pawn is inside it waits
// DepartDelay seconds (someone stepping out cancels), then the server travels everyone to UGameLoopSettings::RunMap with
// a new random run seed (RunTravel::MakeRunURL). Server-only logic; a grey box floor shows where the cab is.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LobbyRunLift.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

UCLASS()
class TYPICALSHOOTER_API ALobbyRunLift : public AActor
{
	GENERATED_BODY()

public:
	ALobbyRunLift();

	/** Seconds all players must stay inside before the lift departs. */
	UPROPERTY(EditAnywhere, Category = "Lobby", meta = (ClampMin = 0, Units = "s"))
	float DepartDelay = 0.f;

	/** Every player has a pawn and it stands inside the cab; false without players. */
	bool AreAllPlayersInside() const;
	bool IsInside(const AActor* Actor) const;
	bool IsDeparting() const { return bDeparting; }
	bool HasDeparted() const { return bDeparted; }

	/** Tests: called with the travel URL instead of UWorld::ServerTravel. */
	void SetTravelOverride(TFunction<void(const FString&)> Override) { TravelOverride = MoveTemp(Override); }

	virtual void Tick(float DeltaSeconds) override;

private:
	void Depart();

	UPROPERTY(VisibleAnywhere, Category = "Lobby")
	TObjectPtr<UBoxComponent> Cab;

	UPROPERTY(VisibleAnywhere, Category = "Lobby")
	TObjectPtr<UStaticMeshComponent> Floor;

	bool bDeparting = false;
	bool bDeparted = false;
	float DepartTimeLeft = 0.f;
	TFunction<void(const FString&)> TravelOverride;
};
