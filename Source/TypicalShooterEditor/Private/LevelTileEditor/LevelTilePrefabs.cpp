#include "LevelTileEditor/LevelTilePrefabs.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetToolsModule.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelTileEditor/LevelTileEditorSettings.h"
#include "ScopedTransaction.h"
#include "UObject/Package.h"

UClass* LevelTilePrefabs::GetParentClass(const ULevelTile& Tile, const ULevelTileSet* Template)
{
	if (!Tile.Prefab.IsNull())
	{
		return Tile.Prefab.LoadSynchronous();
	}
	if (!Template)
	{
		return nullptr;
	}
	for (const ULevelTile* Candidate : Template->GetTiles())
	{
		const bool bGeneral = Candidate && Candidate->Role == Tile.Role;
		if (bGeneral && !Candidate->Prefab.IsNull())
		{
			return Candidate->Prefab.LoadSynchronous();
		}
	}
	return nullptr;
}

UBlueprint* LevelTilePrefabs::CreatePrefab(ULevelTile& Tile, const ULevelTileSet* Template)
{
	UClass* Parent = GetParentClass(Tile, Template);
	if (!Parent || !FKismetEditorUtilities::CanCreateBlueprintOfClass(Parent))
	{
		return nullptr;
	}
	const ULevelTileEditorSettings& Settings = ULevelTileEditorSettings::Get();
	FString Name = Tile.GetName();
	Name.RemoveFromStart(Settings.TilePrefix);
	const FString Folder = FPackageName::GetLongPackagePath(Tile.GetPackage()->GetName());
	FString PackageName;
	FString AssetName;
	FAssetToolsModule::GetModule().Get().CreateUniqueAssetName(Folder / (Settings.PrefabPrefix + Name), TEXT(""), PackageName, AssetName);

	UPackage* Package = CreatePackage(*PackageName);
	UBlueprint* Created = FKismetEditorUtilities::CreateBlueprint(Parent, Package, *AssetName, BPTYPE_Normal,
		UBlueprint::StaticClass(), UBlueprintGeneratedClass::StaticClass());
	if (!Created)
	{
		return nullptr;
	}
	FAssetRegistryModule::AssetCreated(Created);
	Package->MarkPackageDirty();

	const FScopedTransaction Transaction(LevelTileEditorText::Get(ELevelTileEditorText::CreatePrefabUndo));
	FProperty* Property = ULevelTile::StaticClass()->FindPropertyByName(GET_MEMBER_NAME_CHECKED(ULevelTile, Prefab));
	Tile.Modify();
	Tile.PreEditChange(Property);
	Tile.Prefab = Created->GeneratedClass.Get();
	FPropertyChangedEvent Event(Property, EPropertyChangeType::ValueSet);
	Tile.PostEditChangeProperty(Event);
	return Created;
}

const ULevelTileSet* LevelTilePrefabs::GetTemplateSet()
{
	return GetDefault<ULevelGenSettings>()->TemplateTileSet.LoadSynchronous();
}
