#include "Enemies/ApplyEnemyContentCommandlet.h"

#include "TypicalShooter.h"
#include "Content/ContentLayout.h"

#if WITH_EDITOR
#include "AIController.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/Blueprint.h"
#include "Engine/World.h"
#include "Enemies/EnemyTypesContent.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "Enemies/Types/EnemyBuffer.h"
#include "Enemies/Types/EnemyCaster.h"
#include "Enemies/Types/EnemyCyberDog.h"
#include "Enemies/Types/EnemyHacker.h"
#include "Enemies/Types/EnemyImpDrone.h"
#include "Enemies/Types/EnemySummoner.h"
#include "HAL/FileManager.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "LevelGen/Rooms/LevelEncounter.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UI/Style/HudAssetPackages.h"
#include "UObject/Package.h"
#include "UObject/UObjectHash.h"

namespace ApplyEnemyContent
{
	constexpr const TCHAR* LevelPath = TEXT("/Game/Levels/Maps/Common/Common/Common/Lvl_FirstPerson.Lvl_FirstPerson");
	constexpr int32 ShooterWaves = 3;

	UClass* ParentOf(const TCHAR* Name)
	{
		using namespace EnemyTypesContent;
		const TMap<FString, UClass*> Parents = {
			{CyberDog, AEnemyCyberDog::StaticClass()}, {ImpDrone, AEnemyImpDrone::StaticClass()},
			{Caster, AEnemyCaster::StaticClass()}, {Hacker, AEnemyHacker::StaticClass()},
			{Buffer, AEnemyBuffer::StaticClass()}, {Summoner, AEnemySummoner::StaticClass()}};
		return Parents.FindRef(Name);
	}

	/** BP_Enemy_<Name> of its type class, compiled, with Configure applied to its class defaults and saved. */
	UClass* MakeTypeBlueprint(const TCHAR* Name, TFunctionRef<void(AEnemyCharacter&)> Configure)
	{
		const FString AssetName = FString::Printf(TEXT("BP_Enemy_%s"), Name);
		UPackage* Package = CreatePackage(*FString::Printf(TEXT("%s/%s"), EnemyTypesContent::Folder, *AssetName));
		Package->FullyLoad();
		UBlueprint* Blueprint = FindObject<UBlueprint>(Package, *AssetName);
		if (!Blueprint)
		{
			Blueprint = FKismetEditorUtilities::CreateBlueprint(ParentOf(Name), Package, FName(*AssetName), BPTYPE_Normal);
			FAssetRegistryModule::AssetCreated(Blueprint);
		}
		FKismetEditorUtilities::CompileBlueprint(Blueprint);
		Configure(*CastChecked<AEnemyCharacter>(Blueprint->GeneratedClass->GetDefaultObject()));
		HudAssetPackages::Save(*Blueprint);
		return Blueprint->GeneratedClass;
	}

	bool MakeTypeBlueprints()
	{
		const UClass* Shooter = LoadClass<AEnemyCharacter>(nullptr, EnemyTypesContent::ShooterPath);
		if (!Shooter)
		{
			UE_LOG(LogTypicalShooter, Error, TEXT("ApplyEnemyContent: no %s"), EnemyTypesContent::ShooterPath);
			return false;
		}
		const TSubclassOf<AController> Controller = Shooter->GetDefaultObject<APawn>()->AIControllerClass;
		TMap<FString, UClass*> Made;
		for (const TCHAR* Name : EnemyTypesContent::GetTypeNames())
		{
			Made.Add(Name, MakeTypeBlueprint(Name, [&Controller, &Made](AEnemyCharacter& Enemy)
			{
				Enemy.AIControllerClass = Controller;
				if (AEnemySummoner* Summoner = Cast<AEnemySummoner>(&Enemy))
				{
					Summoner->MinionClass = Made.FindRef(EnemyTypesContent::CyberDog);
				}
			}));
		}
		return true;
	}

	bool ApplyEncounters()
	{
		using EnemyTypesContent::EArenaStyle;
		const TPair<const TCHAR*, EArenaStyle> Encounters[] = {{TEXT("DA_Encounter_Security"), EArenaStyle::Security},
			{TEXT("DA_Encounter_Ritual"), EArenaStyle::Ritual}, {TEXT("DA_Encounter_Hellfire"), EArenaStyle::Hellfire}};
		bool bOk = true;
		for (const TPair<const TCHAR*, EArenaStyle>& Entry : Encounters)
		{
			const FString Path = ContentLayout::ToObjectPath(ContentLayout::GetGreyPath(Entry.Key));
			ULevelEncounter* Encounter = LoadObject<ULevelEncounter>(nullptr, *Path);
			if (!Encounter)
			{
				UE_LOG(LogTypicalShooter, Error, TEXT("ApplyEnemyContent: no encounter %s"), *Path);
				bOk = false;
				continue;
			}
			EnemyTypesContent::AddTypesToPool(*Encounter, Entry.Value);
			bOk &= HudAssetPackages::Save(*Encounter);
		}
		return bOk;
	}

	/** The level's wave spawners (external actor packages: a commandlet loads the level without them). */
	TArray<TPair<AEnemyWaveSpawner*, UPackage*>> LoadSpawners(const UWorld& Level)
	{
		const FString ExternalDir = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("__ExternalActors__"),
			FPaths::GetPath(FString(LevelPath)).RightChop(6), FPackageName::GetShortName(Level.GetPackage()));
		TArray<FString> Files;
		IFileManager::Get().FindFilesRecursive(Files, *ExternalDir, TEXT("*.uasset"), true, false);
		TArray<TPair<AEnemyWaveSpawner*, UPackage*>> Spawners;
		for (const FString& File : Files)
		{
			FString PackageName;
			if (!FPackageName::TryConvertFilenameToLongPackageName(File, PackageName))
			{
				continue;
			}
			UPackage* Package = LoadPackage(nullptr, *PackageName, LOAD_None);
			ForEachObjectWithPackage(Package, [&Spawners, Package](UObject* Object)
			{
				AEnemyWaveSpawner* Spawner = Cast<AEnemyWaveSpawner>(Object);
				if (Spawner && !Spawner->HasAnyFlags(RF_ClassDefaultObject))
				{
					Spawners.Add({Spawner, Package});
				}
				return true;
			});
		}
		return Spawners;
	}

	bool ApplyLevelWaves()
	{
		const UWorld* Level = LoadObject<UWorld>(nullptr, LevelPath);
		if (!Level || !Level->PersistentLevel)
		{
			UE_LOG(LogTypicalShooter, Error, TEXT("ApplyEnemyContent: cannot load %s"), LevelPath);
			return false;
		}
		const TArray<FEnemyWave> TypeWaves = EnemyTypesContent::MakeTypeWaves();
		bool bOk = true;
		for (const TPair<AEnemyWaveSpawner*, UPackage*>& Entry : LoadSpawners(*Level))
		{
			TArray<FEnemyWave>& Waves = Entry.Key->Waves;
			Waves.SetNum(FMath::Min(Waves.Num(), ShooterWaves));
			Waves.Append(TypeWaves);
			bOk &= HudAssetPackages::SavePackage(*Entry.Value);
			UE_LOG(LogTypicalShooter, Display, TEXT("ApplyEnemyContent: %s has %d waves"), *Entry.Key->GetName(), Waves.Num());
		}
		return bOk;
	}
}
#endif

int32 UApplyEnemyContentCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
	using namespace ApplyEnemyContent;
	bool bOk = MakeTypeBlueprints();
	bOk &= ApplyEncounters();
	bOk &= ApplyLevelWaves();
	UE_LOG(LogTypicalShooter, Display, TEXT("ApplyEnemyContent: %s"), bOk ? TEXT("done") : TEXT("FAILED"));
	return bOk ? 0 : 1;
#else
	return 1;
#endif
}
