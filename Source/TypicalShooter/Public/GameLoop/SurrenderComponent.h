// Leaving the shift (GameLoop R16): in a run a living player may give up. F10 / Menu opens a confirmation warning that
// all the loot found is lost; A / Enter confirms (the server kills the player: a surrender counts as a death), B / right
// mouse cancels. Lives on the player controller; the dialog is local, the death goes through the server.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SurrenderComponent.generated.h"

class SWidget;
class UInputMappingContext;
class UPlayerLifeComponent;

UCLASS(ClassGroup = (GameLoop), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API USurrenderComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USurrenderComponent();

	/** The dialog's keys (A / Enter, B / right mouse) while it is open; consumes them. */
	static constexpr int32 DialogIMCPriority = 2;

	/** Opens the dialog when the own pawn is alive in a run (mortal); closes it when open. */
	void ToggleDialog();
	void OpenDialog();
	/** Leaves the shift: closes the dialog and asks the server for the death. */
	void Confirm();
	void Cancel();

	bool IsDialogOpen() const { return bDialogOpen; }
	/** The own pawn is alive in a run. */
	bool CanSurrender() const;

	static USurrenderComponent* Find(const AActor* Controller);

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION(Server, Reliable)
	void ServerSurrender();

	void Surrender() const;
	void CloseDialog();
	void ShowDialog();
	void HideDialog();
	void SetDialogInput(bool bEnabled);
	UPlayerLifeComponent* FindOwnLife() const;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> DialogIMC;

	bool bDialogOpen = false;
	TSharedPtr<SWidget> Dialog;
};
