// The full run (RunBiomes R5, R6): DA_Run_Default over the catalogue's biomes, made once.

#include "Run/BiomeContent.h"

#if WITH_EDITOR

#include "TypicalShooter.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelLayoutProfile.h"
#include "Run/RunDefinition.h"
#include "Run/RunLevels.h"

namespace BiomeContentRunImpl
{
	const TCHAR* RunPath = TEXT("/Game/Levels/Runs/Common/Common/Common/DA_Run_Default");
	const TCHAR* ProfilePath = TEXT("/Game/Levels/Runs/Common/Common/Common/DA_Layout_Default");

	const ULevelBiome* LoadBiome(const RunBiomeCatalogue::FBiome& Biome)
	{
		const FString Path = BiomeContent::GetBiomePath(Biome);
		return LoadObject<ULevelBiome>(nullptr, *(Path + TEXT(".") + FPackageName::GetShortName(Path)));
	}

	/** The levels' shared shape: made with the default numbers if missing, then tuned by hand. */
	const ULevelLayoutProfile* LoadOrCreateProfile()
	{
		bool bCreated = false;
		ULevelLayoutProfile* Profile = BiomeContent::LoadOrCreate<ULevelLayoutProfile>(ProfilePath, bCreated);
		if (Profile && bCreated)
		{
			HudAssetPackages::Save(*Profile);
		}
		return Profile;
	}
}

bool BiomeContent::MakeRun()
{
	using namespace BiomeContentRunImpl;
	bool bCreated = false;
	URunDefinition* Run = LoadOrCreate<URunDefinition>(RunPath, bCreated);
	if (Run && bCreated)
	{
		Run->Levels = RunBiomeCatalogue::MakeLevels(LoadBiome, LoadOrCreateProfile());
		HudAssetPackages::Save(*Run);
	}
	if (Run)
	{
		MakeFinale(*Run);
	}
	const TArray<FString> Problems = Run ? RunLevels::Validate(*Run) : TArray<FString>{TEXT("no run")};
	for (const FString& Problem : Problems)
	{
		UE_LOG(LogTypicalShooter, Error, TEXT("ApplyBiomesContent: %s: %s"), RunPath, *Problem);
	}
	return Problems.IsEmpty();
}

#endif
