#include "GameLoop/RunTravel.h"

#include "GameLoop/GameLoopSettings.h"
#include "Kismet/GameplayStatics.h"

int32 RunTravel::ParseRunSeed(const FString& Options)
{
	const FString Value = UGameplayStatics::ParseOption(Options, GetDefault<UGameLoopSettings>()->RunSeedOption);
	if (Value.IsEmpty() || !Value.IsNumeric())
	{
		return 0;
	}
	return FMath::Max(0, FCString::Atoi(*Value));
}

FString RunTravel::MakeRunURL(const FString& Map, const int32 RunSeed)
{
	const UGameLoopSettings* Settings = GetDefault<UGameLoopSettings>();
	return FString::Format(*Settings->RunURLFormat, {Map, Settings->RunSeedOption, RunSeed});
}
