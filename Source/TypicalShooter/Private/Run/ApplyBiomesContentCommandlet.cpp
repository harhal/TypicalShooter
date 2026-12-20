#include "Run/ApplyBiomesContentCommandlet.h"

#if WITH_EDITOR

#include "Run/BiomeContent.h"

int32 UApplyBiomesContentCommandlet::Main(const FString& Params)
{
	return BiomeContent::MakeStyles() ? 0 : 1;
}

#else

int32 UApplyBiomesContentCommandlet::Main(const FString& Params)
{
	return 1;
}

#endif
