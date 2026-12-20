#include "Run/ApplyBiomesContentCommandlet.h"

#if WITH_EDITOR

#include "Run/BiomeContent.h"

int32 UApplyBiomesContentCommandlet::Main(const FString& Params)
{
	const bool bStyles = BiomeContent::MakeStyles();
	const bool bBiomes = bStyles && BiomeContent::MakeBiomes();
	const bool bRun = bBiomes && BiomeContent::MakeRun();
	return bRun ? 0 : 1;
}

#else

int32 UApplyBiomesContentCommandlet::Main(const FString& Params)
{
	return 1;
}

#endif
