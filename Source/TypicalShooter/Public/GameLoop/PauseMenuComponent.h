// The pause menu on the player's own machine (GameLoop R16, R17): Esc (Shift+Esc in the editor, where Esc ends PIE) /
// gamepad Menu toggles it. While open it takes the input (dialog context: up / down choose, A / Enter select, B / right
// mouse back; movement, look and attacks ignored, cursor shown) but the game goes on. Resume closes it, Key bindings
// opens that screen, Clock out (in a run, alive) asks to confirm and then leaves the shift through the surrender
// component, Quit leaves the game (ends PIE in the editor). Lives on the player controller; nothing replicated.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameLoop/PauseMenu.h"
#include "PauseMenuComponent.generated.h"

class SPauseMenu;
class UInputMappingContext;

UCLASS(ClassGroup = (GameLoop), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UPauseMenuComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPauseMenuComponent();

	/** The dialog context's keys while open; consumes them. */
	static constexpr int32 DialogIMCPriority = 2;

	void Toggle();
	void Open();
	void Close();
	/** Up / down (+1 = down). */
	void Navigate(int32 Direction);
	void Confirm();
	void Cancel();
	/** Mouse: hover selects, click activates. */
	void HoverItem(EPauseMenuItem Item);
	void ActivateItem(EPauseMenuItem Item);

	bool IsOpen() const { return bOpen; }
	const FPauseMenuState& GetState() const { return State; }
	/** The menu shown on this machine; null without a local player / viewport. */
	TSharedPtr<SPauseMenu> GetWidget() const { return Widget; }

	static UPauseMenuComponent* Find(const AActor* Controller);

	/** Test hook: called instead of quitting the game. */
	void SetQuitOverride(TFunction<void()> Override) { QuitOverride = MoveTemp(Override); }

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void Run(EPauseMenuAction Action);
	void Refresh();
	void ShowWidget();
	void HideWidget();
	void SetMenuInput(bool bEnabled);
	bool CanClockOut() const;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> DialogIMC;

	bool bOpen = false;
	FPauseMenuState State;
	TSharedPtr<SPauseMenu> Widget;
	TFunction<void()> QuitOverride;
};
