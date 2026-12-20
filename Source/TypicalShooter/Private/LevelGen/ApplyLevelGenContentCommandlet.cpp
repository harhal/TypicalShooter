#include "LevelGen/ApplyLevelGenContentCommandlet.h"

#include "TypicalShooter.h"

#if WITH_EDITOR

#include "LevelGen/LevelGenContentUtils.h"
#include "ActorFactories/ActorFactory.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Builders/CubeBuilder.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Editor.h"
#include "Loot/LootTable.h"
#include "Engine/Blueprint.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "LevelGen/LevelBiome.h"
#include "Run/RunDefinition.h"
#include "LevelGen/Rooms/LevelRoomStyle.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "Misc/PackageName.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "UI/Style/HudAssetPackages.h"
#include "UObject/SavePackage.h"
#include "UI/Style/ItemIcons.h"

namespace LevelGenContent
{
	const TCHAR* FoundryPath = TEXT("/Game/Biomes/Foundry/DA_Biome_Foundry.DA_Biome_Foundry");
	const TCHAR* RunPath = TEXT("/Game/LevelGen/Run/DA_Run_Default.DA_Run_Default");
	const TCHAR* LootTablePath = TEXT("/Game/Inventory/Loot/DA_LootTable_TestCrate.DA_LootTable_TestCrate");
	/** Navmesh bounds around the builder: wide enough for a level of radius 8, high enough for the levels. */
	const FVector NavBoundsSize(16000.0, 16000.0, 4000.0);

	void SetMaterialOverrides(ULevelRoomStyle& Style, const TArray<TPair<ELevelTileRole, UMaterialInterface*>>& Materials)
	{
		Style.MaterialOverrides.Reset();
		for (const TPair<ELevelTileRole, UMaterialInterface*>& Material : Materials)
		{
			FLevelMaterialOverride& Override = Style.MaterialOverrides.AddDefaulted_GetRef();
			Override.Role = Material.Key;
			Override.Material = Material.Value;
		}
	}

	UObject* CopyAsset(const UObject& Source, const FString& Path)
	{
		UObject* Copy = HudAssetPackages::FindOrCreate(Path, Source.GetClass());
		for (TFieldIterator<FProperty> It(Source.GetClass()); It; ++It)
		{
			if (!It->HasAnyPropertyFlags(CPF_Transient) && It->GetOwnerClass() != UObject::StaticClass())
			{
				It->CopyCompleteValue_InContainer(Copy, &Source);
			}
		}
		return Copy;
	}

	ULevelBiome* MakeBiome()
	{
		ULevelBiome* Biome = HudAssetPackages::FindOrCreate<ULevelBiome>(FString::Printf(TEXT("%s/Test/DA_Biome_Test"), Root));
		Biome->DisplayName = INVTEXT("Test Halls");
		Biome->Icon = ItemIcons::Find(TEXT("Core")); // placeholder pixel icons until biome icons are drawn
		Biome->LootTable = LoadObject<ULootTable>(nullptr, LootTablePath);
		if (ULootTable* Table = LoadObject<ULootTable>(nullptr, LootTablePath))
		{
			// Junk for the shop (LevelStructures R7).
			Table->JunkCount = FLootIntRange(1, 3);
			HudAssetPackages::Save(*Table);
		}
		else
		{
			UE_LOG(LogTypicalShooter, Error, TEXT("ApplyLevelGenContent: no loot table %s"), LootTablePath);
		}
		HudAssetPackages::Save(*Biome);
		return Biome;
	}

}

namespace LevelGenContent
{
	void AddEnvironment(UWorld& World, const FVector& NavCenter)
	{
		ADirectionalLight* Sun = World.SpawnActor<ADirectionalLight>(FVector(0.0, 0.0, 2000.0), FRotator(-50.0, 30.0, 0.0));
		Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
		CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent())->SetAtmosphereSunLight(true);
		ASkyLight* Sky = World.SpawnActor<ASkyLight>(FVector(0.0, 0.0, 2000.0), FRotator::ZeroRotator);
		Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable);
		Sky->GetLightComponent()->bRealTimeCapture = true;
		World.SpawnActor<ASkyAtmosphere>(FVector::ZeroVector, FRotator::ZeroRotator);

		ANavMeshBoundsVolume* Bounds = World.SpawnActor<ANavMeshBoundsVolume>(NavCenter, FRotator::ZeroRotator);
		UCubeBuilder* Cube = NewObject<UCubeBuilder>();
		Cube->X = NavBoundsSize.X;
		Cube->Y = NavBoundsSize.Y;
		Cube->Z = NavBoundsSize.Z;
		UActorFactory::CreateBrushForVolumeActor(Bounds, Cube);

		// The builder moves the player start onto the entrance.
		World.SpawnActor<APlayerStart>(FVector(0.0, 0.0, 200.0), FRotator::ZeroRotator);
	}

	bool SaveMap(UWorld& World)
	{
		UPackage* Package = World.GetPackage();
		Package->MarkPackageDirty();
		const FString Filename = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetMapPackageExtension());
		FSavePackageArgs SaveArgs;
		SaveArgs.TopLevelFlags = RF_Standalone;
		const bool bSaved = UPackage::SavePackage(Package, &World, *Filename, SaveArgs);
		UE_LOG(LogTypicalShooter, Display, TEXT("ApplyLevelGenContent: %s %s"), bSaved ? TEXT("saved") : TEXT("could not save"), *Filename);
		return bSaved;
	}

	UWorld* CreateMap(const TCHAR* Path, const FVector& NavCenter)
	{
		UPackage* Package = CreatePackage(Path);
		// A map made again (the tile workshop) replaces the file on disk: without this the new package counts as partially
		// loaded and cannot be saved.
		Package->MarkAsFullyLoaded();
		const UWorld::InitializationValues Init = UWorld::InitializationValues().ShouldSimulatePhysics(false).EnableTraceCollision(true)
			.CreateNavigation(false).CreateAISystem(false).CreateWorldPartition(false);
		UWorld* World = UWorld::CreateWorld(EWorldType::Editor, false, FName(FPackageName::GetLongPackageAssetName(Path)), Package, false,
			ERHIFeatureLevel::Num, &Init);
		World->SetFlags(RF_Public | RF_Standalone);
		if (GEditor)
		{
			GEditor->InitBuilderBrush(World);
		}
		AddEnvironment(*World, NavCenter);
		FAssetRegistryModule::AssetCreated(World);
		return World;
	}

	bool MakeMap(const TCHAR* Path, UClass* BuilderClass, const FVector& NavCenter, TFunctionRef<bool(AActor&)> Configure)
	{
		UWorld* World = nullptr;
		bool bCreated = false;
		if (FPackageName::DoesPackageExist(Path))
		{
			World = UWorld::FindWorldInPackage(LoadPackage(nullptr, Path, LOAD_None));
		}
		if (!World)
		{
			World = CreateMap(Path, NavCenter);
			World->SpawnActor<AActor>(BuilderClass, FTransform::Identity);
			bCreated = true;
		}
		bool bHasBuilder = false;
		// The persistent level directly: a loaded, uninitialized world has no level list for TActorIterator.
		for (AActor* Actor : World->PersistentLevel->Actors)
		{
			if (Actor && Actor->IsA(BuilderClass))
			{
				Actor->Modify();
				bHasBuilder = Configure(*Actor) || bHasBuilder;
			}
		}
		if (!bHasBuilder)
		{
			UE_LOG(LogTypicalShooter, Error, TEXT("ApplyLevelGenContent: %s has no %s"), Path, *BuilderClass->GetName());
		}
		const bool bSaved = bHasBuilder && SaveMap(*World);
		if (bCreated)
		{
			World->DestroyWorld(false);
		}
		return bSaved;
	}
}

int32 UApplyLevelGenContentCommandlet::Main(const FString& Params)
{
	if (FParse::Param(*Params, TEXT("SlumsOnly")))
	{
		// Only the slums tiles, over the grey content already applied.
		return SlumsContent::Apply() ? 0 : 1;
	}
	ULevelBiome* Biome = LevelGenContent::MakeBiome();
	FLevelGreyPieces Pieces = LevelRoomsContent::MakePieces();
	Pieces.PuzzlePieces = RunContent::MakePuzzlePrefabs();
	const ULevelTileSet* GreySet = LevelTilesContent::MakeGreySet(Pieces);
	const bool bStyles = RunContent::Apply(*Biome, *GreySet, Pieces.Boss);
	// The run's biomes and DA_Run_Default come from -run=ApplyBiomesContent (RunBiomes R5): used if made already.
	const ULevelBiome* Foundry = LoadObject<ULevelBiome>(nullptr, LevelGenContent::FoundryPath);
	const URunDefinition* Run = LoadObject<URunDefinition>(nullptr, LevelGenContent::RunPath);
	const bool bTiles = bStyles && LevelTilesContent::MakeWorkshop(*GreySet, *Biome, Foundry);
	const bool bRooms = LevelRoomsContent::MakeMap(*Biome, Run);
	const bool bSlums = bTiles && SlumsContent::Apply();
	return bTiles && bRooms && bSlums ? 0 : 1;
}

#else

int32 UApplyLevelGenContentCommandlet::Main(const FString& Params)
{
	return 1;
}

#endif
