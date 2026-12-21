#include "HudItemIconsStep.h"

#if WITH_EDITOR

#include "TypicalShooter.h"
#include "HudAssetPackages.h"
#include "HudTextureImport.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "InventoryItemManifest.h"
#include "ItemsContainer.h"
#include "Loot/LootItemTemplate.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UObject/UObjectHash.h"
#include "PowerGrid/DefaultLoadout.h"
#include "StructUtils/InstancedStruct.h"
#include "UI/Style/ItemIcons.h"

namespace HudItemIconsStep
{
	bool ImportIcons()
	{
		TArray<FString> Files;
		IFileManager::Get().FindFiles(Files, *FPaths::Combine(FPaths::ProjectDir(), TEXT("SourceArt/UI/Icons/T_Icon_*.png")), true, false);
		bool bOk = Files.Num() > 0;
		for (const FString& File : Files)
		{
			const FString Source = FString::Printf(TEXT("SourceArt/UI/Icons/%s"), *File);
			const FString Package = FString::Printf(TEXT("%s/%s"), ItemIcons::Folder, *FPaths::GetBaseFilename(File));
			bOk &= HudTextureImport::Import(*Source, *Package) != nullptr;
		}
		return bOk;
	}

	bool IsPlaceholder(const UTexture2D* Icon)
	{
		return !Icon || Icon->GetName() == TEXT("T_UE_Logo_M");
	}

	bool AssignLootIcons()
	{
		bool bOk = true;
		for (const TCHAR* Path : ItemIcons::LootTemplates)
		{
			ULootItemTemplate* Template = LoadObject<ULootItemTemplate>(nullptr, Path);
			UTexture2D* Icon = ItemIcons::Find(ItemIcons::ForName(Path));
			if (!Template || !Icon)
			{
				UE_LOG(LogTypicalShooter, Error, TEXT("ImportHudAssets: no template or icon for %s"), Path);
				bOk = false;
				continue;
			}
			bool bChanged = Template->DefaultIcon != Icon;
			Template->DefaultIcon = Icon;
			for (TPair<TObjectPtr<const ULootRarity>, TObjectPtr<UTexture2D>>& Pair : Template->IconsByRarity)
			{
				if (IsPlaceholder(Pair.Value))
				{
					Pair.Value = Icon;
					bChanged = true;
				}
			}
			if (bChanged)
			{
				bOk &= HudAssetPackages::Save(*Template);
			}
		}
		return bOk;
	}

	bool AssignAll(TArray<FInstancedStruct>& Manifests)
	{
		bool bChanged = false;
		for (FInstancedStruct& Entry : Manifests)
		{
			if (FInventoryItemManifest* Manifest = Entry.GetMutablePtr<FInventoryItemManifest>())
			{
				bChanged |= ItemIcons::AssignIcon(*Manifest);
			}
		}
		return bChanged;
	}

	/** Blueprint class defaults: the character's starting items, the container's hand-made manifest. */
	bool AssignBlueprintDefaults()
	{
		bool bOk = true;
		if (UClass* Character = LoadClass<UObject>(nullptr, TEXT("/Game/Characters/Blueprints/Common/Common/Common/BP_FirstPersonCharacter.BP_FirstPersonCharacter_C")))
		{
			bool bChanged = false;
			if (TArray<FStartingInventoryItem>* Items = ItemIcons::GetStartingItems(*Character->GetDefaultObject()))
			{
				for (FStartingInventoryItem& Item : *Items)
				{
					bChanged |= ItemIcons::AssignIcon(Item.Manifest);
				}
			}
			if (bChanged)
			{
				bOk &= HudAssetPackages::Save(*Character->ClassGeneratedBy);
			}
		}
		if (UClass* Container = LoadClass<AItemsContainer>(nullptr, TEXT("/Game/Items/Blueprints/Common/Common/Common/BP_ItemsContainer.BP_ItemsContainer_C")))
		{
			if (AssignAll(Container->GetDefaultObject<AItemsContainer>()->ItemsManifest))
			{
				bOk &= HudAssetPackages::Save(*Container->ClassGeneratedBy);
			}
		}
		return bOk;
	}

	/** Level-placed containers (One File Per Actor: each actor saves its own external package). */
	bool AssignLevelContainers()
	{
		const UWorld* Level = LoadObject<UWorld>(nullptr, ItemIcons::LevelPath);
		if (!Level || !Level->PersistentLevel)
		{
			UE_LOG(LogTypicalShooter, Error, TEXT("ImportHudAssets: cannot load %s"), ItemIcons::LevelPath);
			return false;
		}
		// A commandlet loads the level without its external actors: load their packages explicitly.
		const FString ExternalDir = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("__ExternalActors__"),
			FPaths::GetPath(FString(ItemIcons::LevelPath)).RightChop(6), FPackageName::GetShortName(Level->GetPackage()));
		TArray<FString> Files;
		IFileManager::Get().FindFilesRecursive(Files, *ExternalDir, TEXT("*.uasset"), true, false);
		bool bOk = true;
		for (const FString& File : Files)
		{
			FString PackageName;
			if (!FPackageName::TryConvertFilenameToLongPackageName(File, PackageName))
			{
				continue;
			}
			UPackage* Package = LoadPackage(nullptr, *PackageName, LOAD_None);
			ForEachObjectWithPackage(Package, [&bOk, Package](UObject* Object)
			{
				AItemsContainer* Container = Cast<AItemsContainer>(Object);
				if (Container && !Container->HasAnyFlags(RF_ClassDefaultObject) && AssignAll(Container->ItemsManifest))
				{
					bOk &= HudAssetPackages::SavePackage(*Package);
				}
				return true;
			});
		}
		return bOk;
	}
}

bool HudItemIconsStep::Run()
{
	return ImportIcons() && AssignLootIcons() && AssignBlueprintDefaults() && AssignLevelContainers();
}

#endif
