#include "LevelGen/LevelSeeds.h"

namespace LevelSeeds
{
	int32 MakeLevelSeed(const int32 RunSeed, const int32 LevelNumber, const int32 ExitIndex)
	{
		const uint32 Hash = HashCombine(HashCombine(GetTypeHash(RunSeed), GetTypeHash(LevelNumber)), GetTypeHash(ExitIndex));
		const int32 Result = static_cast<int32>(Hash & 0x7fffffff);
		return Result != 0 ? Result : 1;
	}

	int32 MakeContainerSeed(const int32 LevelSeed, const int32 Index)
	{
		const uint32 Hash = HashCombine(HashCombine(GetTypeHash(LevelSeed), GetTypeHash(Index)), GetTypeHash(FStringView(TEXT("LevelContainer"))));
		const int32 Result = static_cast<int32>(Hash & 0x7fffffff);
		return Result != 0 ? Result : 1;
	}

	uint32 Salt(const int32 Seed, const TCHAR* Name)
	{
		return HashCombine(GetTypeHash(Seed), GetTypeHash(FStringView(Name)));
	}

	FRandomStream MakeStream(const int32 Seed, const TCHAR* Name)
	{
		return FRandomStream(Salt(Seed, Name));
	}
}
