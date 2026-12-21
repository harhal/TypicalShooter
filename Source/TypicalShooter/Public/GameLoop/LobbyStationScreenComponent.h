// Shows a lobby station's screen on the interacting player's own machine (GameLoop R3, R4): the controller opens it
// when E / X picks an ALobbyStation; B / right mouse (the dialog context), E again or leaving the station's reach close
// it. While open it holds the player like the inventory (ModalScreenInput: no movement / look, cursor; the combat HUD,
// crosshair and interaction list hide). Client-local UI, nothing replicated.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LobbyStationScreenComponent.generated.h"

class ALobbyStation;
class SStationScreen;
class UInputMappingContext;

UCLASS(ClassGroup = (GameLoop), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API ULobbyStationScreenComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	ULobbyStationScreenComponent();

	static constexpr int32 DialogIMCPriority = 2;

	void Open(ALobbyStation* Station);
	void Close();

	bool IsOpen() const { return OpenedStation.IsValid(); }
	ALobbyStation* GetOpenedStation() const { return OpenedStation.Get(); }
	/** The screen shown on this machine; null without a local player / viewport. */
	TSharedPtr<SStationScreen> GetScreen() const { return Screen; }
	/** The owner's pawn is within the opened station's reach. */
	bool IsInReach() const;

	static ULobbyStationScreenComponent* Find(const AActor* Controller);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void ShowScreen();
	void HideScreen();
	void SetDialogInput(bool bEnabled);

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> DialogIMC;

	TWeakObjectPtr<ALobbyStation> OpenedStation;
	TSharedPtr<SStationScreen> Screen;
};
