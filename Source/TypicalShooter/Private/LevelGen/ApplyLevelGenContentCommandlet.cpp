#include "LevelGen/ApplyLevelGenContentCommandlet.h"

#include "TypicalShooter.h"

#if WITH_EDITOR

#include "ActorFactories/ActorFactory.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Builders/CubeBuilder.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Editor.h"
#include "Enemies/EnemyCharacter.h"
#include "ItemsContainer.h"
#include "Loot/LootTable.h"
#include "Engine/Blueprint.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelBuilder.h"
#include "LevelGen/LevelEdgeSet.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/LevelTemplateSetValidator.h"
#include "LevelGen/LevelTileTemplate.h"
#include "LevelGen/GreyBox/LevelGreyEdge.h"
#include "LevelGen/GreyBox/LevelGreyTile.h"
#include "Misc/PackageName.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "UI/Style/HudAssetPackages.h"
#include "UObject/SavePackage.h"

namespace LevelGenContent
{
	const TCHAR* Root = TEXT("/Game/LevelGen");
	const TCHAR* MapPath = TEXT("/Game/LevelGen/Lvl_Generated");
	const TCHAR* BorderMaterial = TEXT("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_TopDark.MI_PrototypeGrid_TopDark");
	const TCHAR* EnemyClass = TEXT("/Game/Enemies/Blueprints/BP_Enemy.BP_Enemy_C");
	const TCHAR* LootTablePath = TEXT("/Game/Inventory/Loot/DA_LootTable_TestCrate.DA_LootTable_TestCrate");
	const TCHAR* ContainerClassPath = TEXT("/Game/Inventory/Bllueprints/BP_ItemsContainer.BP_ItemsContainer_C");
	const TCHAR* GateMaterial = TEXT("/Game/LevelPrototyping/Materials/MI_DefaultColorway.MI_DefaultColorway");
	/** Walls are built for floor differences up to this many steps. */
	constexpr int32 MaxWallDifference = 4;
	constexpr float WallHeight = 300.f;
	constexpr float BorderHeight = 600.f;
	/** Navmesh bounds around the builder: wide enough for a level of radius 8, high enough for the levels. */
	const FVector NavBoundsSize(16000.0, 16000.0, 4000.0);

	/** A blueprint of Parent under GreyBox/, compiled; Configure sets its class defaults. */
	template <typename T>
	UClass* MakePrefab(const FString& Name, TFunctionRef<void(T&)> Configure)
	{
		const FString PackagePath = FString::Printf(TEXT("%s/GreyBox/%s"), Root, *Name);
		UPackage* Package = CreatePackage(*PackagePath);
		Package->FullyLoad();
		UBlueprint* Blueprint = FindObject<UBlueprint>(Package, *Name);
		if (!Blueprint)
		{
			Blueprint = FKismetEditorUtilities::CreateBlueprint(T::StaticClass(), Package, FName(*Name), BPTYPE_Normal);
			FAssetRegistryModule::AssetCreated(Blueprint);
		}
		FKismetEditorUtilities::CompileBlueprint(Blueprint);
		Configure(*CastChecked<T>(Blueprint->GeneratedClass->GetDefaultObject()));
		HudAssetPackages::Save(*Blueprint);
		return Blueprint->GeneratedClass;
	}

	UClass* MakeWall(const FString& Name, const float Height, const TCHAR* Material)
	{
		return MakePrefab<ALevelGreyEdge>(Name, [Height, Material](ALevelGreyEdge& Edge)
		{
			Edge.WallHeight = Height;
			if (Material)
			{
				Edge.Material = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(Material));
			}
		});
	}

	ULevelEdgeSet* MakeEdgeSet()
	{
		const float Step = GetDefault<ULevelGenSettings>()->HeightStep;
		ULevelEdgeSet* Set = HudAssetPackages::FindOrCreate<ULevelEdgeSet>(FString::Printf(TEXT("%s/Test/DA_EdgeSet_Test"), Root));
		Set->Pieces.Reset();
		for (int32 Difference = 0; Difference <= MaxWallDifference; ++Difference)
		{
			UClass* Wall = MakeWall(FString::Printf(TEXT("BP_GreyEdge_Wall_%d"), Difference), WallHeight + Difference * Step, nullptr);
			Set->Pieces.Add({ELevelEdgeKind::Wall, Difference, TSoftClassPtr<AActor>(Wall)});
		}
		UClass* Ledge = MakePrefab<ALevelGreyEdge>(TEXT("BP_GreyEdge_Ledge"), [Step](ALevelGreyEdge& Edge) { Edge.LedgeRise = Step; });
		Set->Pieces.Add({ELevelEdgeKind::Ledge, 1, TSoftClassPtr<AActor>(Ledge)});
		Set->Pieces.Add({ELevelEdgeKind::Border, 0, TSoftClassPtr<AActor>(MakeWall(TEXT("BP_GreyEdge_Border"), BorderHeight, BorderMaterial))});
		Set->Pieces.Add({ELevelEdgeKind::EntranceGate, 0, TSoftClassPtr<AActor>(MakeWall(TEXT("BP_GreyEdge_EntranceGate"), BorderHeight, GateMaterial))});
		// A doorway for the exit door (ALevelExit, the builder spawns it).
		UClass* ExitGate = MakePrefab<ALevelGreyEdge>(TEXT("BP_GreyEdge_ExitGate"), [](ALevelGreyEdge& Edge)
		{
			Edge.WallHeight = BorderHeight;
			Edge.Doorway = GetDefault<ALevelExit>()->DoorSize;
			Edge.Material = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(BorderMaterial));
		});
		Set->Pieces.Add({ELevelEdgeKind::ExitGate, 0, TSoftClassPtr<AActor>(ExitGate)});
		HudAssetPackages::Save(*Set);
		return Set;
	}

	/** Open faces as a bit mask over EHexFace (Right = bit 0); Rise = steps up per face. */
	const ULevelTileTemplate* MakeTemplate(const FString& Name, const int32 OpenMask, UClass* Prefab, const float Weight, const TArray<int32>& Rise = {})
	{
		ULevelTileTemplate* Template = HudAssetPackages::FindOrCreate<ULevelTileTemplate>(FString::Printf(TEXT("%s/Test/%s"), Root, *Name));
		Template->Prefab = TSoftClassPtr<AActor>(Prefab);
		Template->Weight = Weight;
		Template->AllowedRotations = 63;
		Template->Faces.SetNum(HexFaces::Num);
		for (int32 Face = 0; Face < HexFaces::Num; ++Face)
		{
			Template->Faces[Face].bCanBePassage = (OpenMask & (1 << Face)) != 0;
			Template->Faces[Face].HeightOffset = Rise.IsValidIndex(Face) ? Rise[Face] : 0;
		}
		HudAssetPackages::Save(*Template);
		return Template;
	}

	ULevelBiome* MakeBiome()
	{
		UClass* Flat = MakePrefab<ALevelGreyTile>(TEXT("BP_GreyTile_Flat"), [](ALevelGreyTile& Tile) { Tile.FaceRise.Init(0, HexFaces::Num); });
		UClass* Ramp = MakePrefab<ALevelGreyTile>(TEXT("BP_GreyTile_Ramp"), [](ALevelGreyTile& Tile) { Tile.FaceRise = {1, 0, 0, 0, 0, 0}; });
		ULevelBiome* Biome = HudAssetPackages::FindOrCreate<ULevelBiome>(FString::Printf(TEXT("%s/Test/DA_Biome_Test"), Root));
		Biome->Templates.Reset();
		Biome->Templates.Add(MakeTemplate(TEXT("DA_Tile_Flat"), 0b111111, Flat, 3.f));
		Biome->Templates.Add(MakeTemplate(TEXT("DA_Tile_Corridor"), 0b001001, Flat, 1.f));
		Biome->Templates.Add(MakeTemplate(TEXT("DA_Tile_Bend"), 0b000101, Flat, 1.f));
		Biome->Templates.Add(MakeTemplate(TEXT("DA_Tile_DeadEnd"), 0b000001, Flat, 1.f));
		Biome->Templates.Add(MakeTemplate(TEXT("DA_Tile_Ramp"), 0b001001, Ramp, 1.f, {1, 0, 0, 0, 0, 0}));
		Biome->Templates.Add(MakeTemplate(TEXT("DA_Tile_RampOpen"), 0b111111, Ramp, 1.f, {1, 0, 0, 0, 0, 0}));
		Biome->DisplayName = INVTEXT("Test Halls");
		Biome->EdgeSet = MakeEdgeSet();
		Biome->LootTable = LoadObject<ULootTable>(nullptr, LootTablePath);
		Biome->ContainerClass = TSoftClassPtr<AItemsContainer>(FSoftObjectPath(ContainerClassPath));
		if (!Biome->LootTable)
		{
			UE_LOG(LogTypicalShooter, Error, TEXT("ApplyLevelGenContent: no loot table %s"), LootTablePath);
		}
		Biome->Waves.Reset();
		if (UClass* Enemy = LoadClass<AEnemyCharacter>(nullptr, EnemyClass))
		{
			for (const int32 Count : {2, 3, 4})
			{
				FEnemyWave Wave;
				Wave.Enemies.Add({Enemy, Count});
				Biome->Waves.Add(Wave);
			}
		}
		else
		{
			UE_LOG(LogTypicalShooter, Error, TEXT("ApplyLevelGenContent: no enemy class %s"), EnemyClass);
		}
		HudAssetPackages::Save(*Biome);
		return Biome;
	}

	void AddEnvironment(UWorld& World)
	{
		ADirectionalLight* Sun = World.SpawnActor<ADirectionalLight>(FVector(0.0, 0.0, 2000.0), FRotator(-50.0, 30.0, 0.0));
		Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
		CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent())->SetAtmosphereSunLight(true);
		ASkyLight* Sky = World.SpawnActor<ASkyLight>(FVector(0.0, 0.0, 2000.0), FRotator::ZeroRotator);
		Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable);
		Sky->GetLightComponent()->bRealTimeCapture = true;
		World.SpawnActor<ASkyAtmosphere>(FVector::ZeroVector, FRotator::ZeroRotator);

		ANavMeshBoundsVolume* Bounds = World.SpawnActor<ANavMeshBoundsVolume>(FVector::ZeroVector, FRotator::ZeroRotator);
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

	/** Creates the map once; afterwards only points its builder at Biome. */
	bool MakeMap(ULevelBiome* Biome)
	{
		UWorld* World = nullptr;
		bool bCreated = false;
		if (FPackageName::DoesPackageExist(MapPath))
		{
			World = UWorld::FindWorldInPackage(LoadPackage(nullptr, MapPath, LOAD_None));
		}
		if (!World)
		{
			UPackage* Package = CreatePackage(MapPath);
			const UWorld::InitializationValues Init = UWorld::InitializationValues().ShouldSimulatePhysics(false).EnableTraceCollision(true)
				.CreateNavigation(false).CreateAISystem(false).CreateWorldPartition(false);
			World = UWorld::CreateWorld(EWorldType::Editor, false, FName(FPackageName::GetLongPackageAssetName(MapPath)), Package, false,
				ERHIFeatureLevel::Num, &Init);
			World->SetFlags(RF_Public | RF_Standalone);
			if (GEditor)
			{
				GEditor->InitBuilderBrush(World);
			}
			AddEnvironment(*World);
			World->SpawnActor<ALevelBuilder>(FVector::ZeroVector, FRotator::ZeroRotator);
			FAssetRegistryModule::AssetCreated(World);
			bCreated = true;
		}
		bool bHasBuilder = false;
		// The persistent level directly: a loaded, uninitialized world has no level list for TActorIterator.
		for (AActor* Actor : World->PersistentLevel->Actors)
		{
			if (ALevelBuilder* Builder = Cast<ALevelBuilder>(Actor))
			{
				Builder->Modify();
				Builder->Biome = Biome;
				bHasBuilder = true;
			}
		}
		if (!bHasBuilder)
		{
			UE_LOG(LogTypicalShooter, Error, TEXT("ApplyLevelGenContent: %s has no ALevelBuilder"), MapPath);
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
	ULevelBiome* Biome = LevelGenContent::MakeBiome();
	const TArray<FString> Problems = LevelTemplateSetValidator::Validate(Biome->GetTemplates());
	for (const FString& Problem : Problems)
	{
		UE_LOG(LogTypicalShooter, Error, TEXT("ApplyLevelGenContent: biome %s: %s"), *Biome->GetName(), *Problem);
	}
	UE_LOG(LogTypicalShooter, Display, TEXT("ApplyLevelGenContent: biome %s: %d templates, validator: %s"), *Biome->GetName(),
		Biome->Templates.Num(), Problems.IsEmpty() ? TEXT("ok") : TEXT("problems found"));
	const bool bMap = LevelGenContent::MakeMap(Biome);
	return Problems.IsEmpty() && bMap ? 0 : 1;
}

#else

int32 UApplyLevelGenContentCommandlet::Main(const FString& Params)
{
	return 1;
}

#endif
