#include "Run/RunTravel.h"

#include "Kismet/GameplayStatics.h"

int32 RunTravel::ParseRunSeed(const FString& Options)
{
	const FString Value = UGameplayStatics::ParseOption(Options, RunSeedOption);
	if (Value.IsEmpty() || !Value.IsNumeric())
	{
		return 0;
	}
	return FMath::Max(0, FCString::Atoi(*Value));
}

FString RunTravel::MakeRunURL(const FString& Map, const int32 RunSeed)
{
	return FString::Printf(TEXT("%s?%s=%d"), *Map, RunSeedOption, RunSeed);
}
