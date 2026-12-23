#include "LevelGen/LevelSeeds.h"

namespace LevelSeeds
{
	static uint32 HashName(const ELevelSeedStream Stream)
	{
		return GetTypeHash(FStringView(StaticEnum<ELevelSeedStream>()->GetNameStringByValue(static_cast<int64>(Stream))));
	}

	int32 MakeLevelSeed(const int32 RunSeed, const int32 LevelNumber, const int32 ExitIndex)
	{
		const uint32 Hash = HashCombine(HashCombine(GetTypeHash(RunSeed), GetTypeHash(LevelNumber)), GetTypeHash(ExitIndex));
		const int32 Result = static_cast<int32>(Hash & MAX_int32);
		return Result != 0 ? Result : 1;
	}

	int32 MakeContainerSeed(const int32 LevelSeed, const int32 Index)
	{
		const uint32 Hash = HashCombine(HashCombine(GetTypeHash(LevelSeed), GetTypeHash(Index)), HashName(ELevelSeedStream::LevelContainer));
		const int32 Result = static_cast<int32>(Hash & MAX_int32);
		return Result != 0 ? Result : 1;
	}

	uint32 Salt(const int32 Seed, const ELevelSeedStream Stream)
	{
		return HashCombine(GetTypeHash(Seed), HashName(Stream));
	}

	FRandomStream MakeStream(const int32 Seed, const ELevelSeedStream Stream)
	{
		return FRandomStream(Salt(Seed, Stream));
	}
}
