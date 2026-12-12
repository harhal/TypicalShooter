// Editor commandlet that checks every level tile, tile set and tile style of the project (LevelTiles R6):
//   UnrealEditor-Cmd.exe <uproject> -run=ValidateLevelTiles -unattended -nopause
// Logs each issue (LogTypicalShooter, warning / error) with its asset; exit code 1 if any error.

#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "ValidateLevelTilesCommandlet.generated.h"

UCLASS()
class TYPICALSHOOTER_API UValidateLevelTilesCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	virtual int32 Main(const FString& Params) override;
};
