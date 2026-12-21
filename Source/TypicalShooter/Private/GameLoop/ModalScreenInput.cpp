#include "GameLoop/ModalScreenInput.h"

#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "Input/GameInputDefinitions.h"
#include "TypicalShooterPlayerController.h"

void ModalScreenInput::Set(APlayerController* Controller, TObjectPtr<UInputMappingContext>& DialogIMC, const int32 Priority, const bool bEnabled)
{
	if (!Controller)
	{
		return;
	}
	// The game goes on: the screen only holds the pawn still.
	Controller->SetIgnoreMoveInput(bEnabled);
	Controller->SetIgnoreLookInput(bEnabled);
	if (UEnhancedInputLocalPlayerSubsystem* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Controller->GetLocalPlayer()))
	{
		if (!DialogIMC)
		{
			DialogIMC = GameInput::LoadContext(EGameInputContext::Dialog);
		}
		if (DialogIMC && bEnabled)
		{
			Input->AddMappingContext(DialogIMC, Priority);
		}
		else if (DialogIMC)
		{
			Input->RemoveMappingContext(DialogIMC);
		}
	}
	if (ATypicalShooterPlayerController* ShooterController = Cast<ATypicalShooterPlayerController>(Controller))
	{
		ShooterController->RefreshScreens();
	}
}
