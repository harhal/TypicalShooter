// Editor commandlet that writes the game's input assets from GameInput's table (InventoryUI R-I1):
//   UnrealEditor-Cmd.exe <uproject> -run=ApplyInputContent -unattended -nopause
// Creates / updates IA_* and IMC_* in /Game/Input/Actions|Contexts/Common/Common/Common (template actions such as IA_ToggleInventory are only
// referenced). Re-run after changing GameInputDefinitions.cpp.

#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "ApplyInputContentCommandlet.generated.h"

UCLASS()
class TYPICALSHOOTER_API UApplyInputContentCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	virtual int32 Main(const FString& Params) override;
};
