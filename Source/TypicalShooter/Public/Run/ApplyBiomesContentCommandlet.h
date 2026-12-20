// Editor commandlet that makes the run's biome content once (RunBiomes R3, R4), after -run=ApplyLevelGenContent:
//   UnrealEditor-Cmd.exe <uproject> -run=ApplyBiomesContent -unattended -nopause
// A folder per room style of RunBiomeCatalogue under /Game/RoomStyles and per biome under /Game/Biomes; assets that
// exist are left as they are.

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
