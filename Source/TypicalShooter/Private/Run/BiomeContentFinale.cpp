// The run's finale (RunBiomes R10): DA_Run_Default's Finale = Boardroom after the last level with a finale layout, its
// lift style's boss a stronger BP_Boss; each made once, only what is missing.

#include "Run/BiomeContent.h"

#if WITH_EDITOR

#include "TypicalShooter.h"
#include "Enemies/EnemyCharacter.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelElevatorStyle.h"
#include "LevelGen/Rooms/LevelLayoutProfile.h"
#include "Run/RunDefinition.h"
#include "Shooting/HealthComponent.h"

namespace BiomeContentFinaleImpl
{
	const TCHAR* ProfilePath = TEXT("/Game/Levels/Runs/Common/Common/Common/DA_Layout_Finale");
	const TCHAR* BossStubPath = TEXT("/Game/Enemies/Blueprints/Common/Test/Common/BP_Boss.BP_Boss_C");
	const TCHAR* BossName = TEXT("BP_Boss_Finale");
	/** The finale boss stub: BP_Boss with this much more health. */
	constexpr float BossHealthScale = 3.f;
	/** The finale's level above the last level's. */
	constexpr int32 LevelStep = 5;

	const ULevelLayoutProfile* LoadOrCreateProfile()
	{
		bool bCreated = false;
		ULevelLayoutProfile* Profile = BiomeContent::LoadOrCreate<ULevelLayoutProfile>(ProfilePath, bCreated);
		if (Profile && bCreated)
		{
			Profile->Rooms.bFinale = true;
			HudAssetPackages::Save(*Profile);
		}
		return Profile;
	}

	/** The finale boss in the finale's enemy folder; made now: stronger than the stub and put into the biome's lift style. */
	void MakeBoss(const ULevelBiome& Boardroom)
	{
		const FString Folder = ContentLayout::GetFolder(ContentLayout::Enemies, TEXT("Blueprints"), BiomeContent::GetBiomeScope(RunBiomeCatalogue::GetFinale()));
		if (FPackageName::DoesPackageExist(Folder / BossName))
		{
			return;
		}
		UClass* Stub = LoadClass<AEnemyCharacter>(nullptr, BossStubPath);
		UClass* Boss = BiomeContent::LoadOrCreateChildPrefab(Folder, BossName, Stub);
		UBlueprint* Blueprint = Boss ? Cast<UBlueprint>(Boss->ClassGeneratedBy) : nullptr;
		ULevelElevatorStyle* Lift = const_cast<ULevelElevatorStyle*>(Boardroom.Rooms.ElevatorStyle.Get());
		if (!Blueprint || !Lift)
		{
			UE_LOG(LogTypicalShooter, Error, TEXT("ApplyBiomesContent: no finale boss (%s)"), Stub ? TEXT("no lift style") : BossStubPath);
			return;
		}
		UHealthComponent* Health = Boss->GetDefaultObject<AEnemyCharacter>()->GetHealth();
		Health->MaxHealth = Stub->GetDefaultObject<AEnemyCharacter>()->GetHealth()->MaxHealth * BossHealthScale;
		HudAssetPackages::Save(*Blueprint);
		Lift->BossClass = Boss;
		HudAssetPackages::Save(*Lift);
	}
}

void BiomeContent::MakeFinale(URunDefinition& Run)
{
	using namespace BiomeContentFinaleImpl;
	const FString Path = GetBiomePath(RunBiomeCatalogue::GetFinale());
	const ULevelBiome* Boardroom = LoadObject<ULevelBiome>(nullptr, *(Path + TEXT(".") + FPackageName::GetShortName(Path)));
	if (!Boardroom)
	{
		UE_LOG(LogTypicalShooter, Error, TEXT("ApplyBiomesContent: no %s for the finale"), *Path);
		return;
	}
	MakeBoss(*Boardroom);
	if (Run.HasFinale())
	{
		return;
	}
	Run.Finale.Biomes = {{Boardroom, 1.f}};
	Run.Finale.Level = FMath::Min(100, (Run.Levels.IsEmpty() ? 1 : Run.Levels.Last().Level) + LevelStep);
	Run.Finale.LayoutProfile = LoadOrCreateProfile();
	HudAssetPackages::Save(Run);
}

#endif
