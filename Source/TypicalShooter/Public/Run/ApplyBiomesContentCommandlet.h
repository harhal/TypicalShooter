// Editor commandlet that makes the run's biome content once (RunBiomes R3, R4), after -run=ApplyLevelGenContent:
//   UnrealEditor-Cmd.exe <uproject> -run=ApplyBiomesContent -unattended -nopause
// The assets of every room style of RunBiomeCatalogue and every biome under /Game/Levels by the content layout
// (BiomeContent.h, Docs/ContentLayout.md); assets that exist are left as they are.

#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "ApplyBiomesContentCommandlet.generated.h"

UCLASS()
class TYPICALSHOOTER_API UApplyBiomesContentCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	virtual int32 Main(const FString& Params) override;
};
