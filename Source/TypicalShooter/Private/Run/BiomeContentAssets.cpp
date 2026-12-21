// Create-once assets of the biome content (RunBiomes R4) and the room style folders' names (R3).

#include "Run/BiomeContent.h"

#if WITH_EDITOR

#include "TypicalShooter.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/Blueprint.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/PackageName.h"

namespace BiomeContentAssetsImpl
{
	using namespace RunBiomeCatalogue;

	FString ObjectPath(const FString& PackagePath)
	{
		return PackagePath + TEXT(".") + FPackageName::GetShortName(PackagePath);
	}

	bool IsOwnedBy(const FBiome& Biome, const FStyle& Style)
	{
		const bool bArena = Style.Kind == EStyleKind::BigArena ? Biome.BigArenas.Contains(Style.Name)
			: Style.Kind == EStyleKind::SmallArena && Biome.SmallArena == Style.Name;
		return bArena || (Style.Kind == EStyleKind::Corridor && Biome.Corridor == Style.Name);
	}

	/** The biome a signature style belongs to; the finale's tier has one biome, its lift included. */
	FString FindOwner(const FStyle& Style)
	{
		for (const FBiome& Biome : GetBiomes())
		{
			if (IsOwnedBy(Biome, Style))
			{
				return Biome.Name;
			}
		}
		return Style.Tier == FinaleTier ? GetFinale().Name : FString(ContentLayout::Common);
	}

	const TCHAR* GetKindPrefix(const EStyleKind Kind)
	{
		switch (Kind)
		{
		case EStyleKind::Corridor: return TEXT("Corridor");
		case EStyleKind::BigArena:
		case EStyleKind::SmallArena: return TEXT("Arena");
		case EStyleKind::Shop: return TEXT("Shop");
		case EStyleKind::RewardRoom: return TEXT("RewardRoom");
		default: return TEXT("Elevator");
		}
	}
}

UObject* BiomeContent::LoadOrCreate(const FString& PackagePath, UClass* Class, bool& bCreated)
{
	bCreated = !FPackageName::DoesPackageExist(PackagePath);
	if (!bCreated)
	{
		UObject* Existing = StaticLoadObject(Class, nullptr, *BiomeContentAssetsImpl::ObjectPath(PackagePath));
		if (!Existing)
		{
			UE_LOG(LogTypicalShooter, Error, TEXT("ApplyLevelGenContent: %s exists but is not a %s"), *PackagePath, *Class->GetName());
		}
		return Existing;
	}
	return HudAssetPackages::FindOrCreate(PackagePath, Class);
}

UClass* BiomeContent::LoadOrCreateChildPrefab(const FString& Folder, const FString& Name, UClass* Parent)
{
	const FString PackagePath = Folder / Name;
	if (FPackageName::DoesPackageExist(PackagePath))
	{
		const UBlueprint* Existing = LoadObject<UBlueprint>(nullptr, *BiomeContentAssetsImpl::ObjectPath(PackagePath));
		return Existing ? Existing->GeneratedClass.Get() : Parent;
	}
	if (!Parent || !FKismetEditorUtilities::CanCreateBlueprintOfClass(Parent))
	{
		UE_LOG(LogTypicalShooter, Warning, TEXT("ApplyLevelGenContent: %s: no blueprint of %s, the tile keeps it"), *PackagePath,
			Parent ? *Parent->GetName() : TEXT("nothing"));
		return Parent;
	}
	UPackage* Package = CreatePackage(*PackagePath);
	UBlueprint* Blueprint = FKismetEditorUtilities::CreateBlueprint(Parent, Package, FName(*Name), BPTYPE_Normal);
	FAssetRegistryModule::AssetCreated(Blueprint);
	FKismetEditorUtilities::CompileBlueprint(Blueprint);
	HudAssetPackages::Save(*Blueprint);
	return Blueprint->GeneratedClass;
}

ContentLayout::FScope BiomeContent::GetStyleScope(const RunBiomeCatalogue::FStyle& Style)
{
	ContentLayout::FScope Scope;
	Scope.Tier = ContentLayout::GetTierFolder(Style.Tier);
	if (Style.bSignature)
	{
		Scope.Biome = BiomeContentAssetsImpl::FindOwner(Style);
	}
	Scope.Room = FString::Printf(TEXT("%s_%s"), BiomeContentAssetsImpl::GetKindPrefix(Style.Kind), *Style.Name);
	return Scope;
}

FString BiomeContent::GetStyleAssetPath(const RunBiomeCatalogue::FStyle& Style, const FString& AssetName)
{
	return ContentLayout::GetLevelsPath(GetStyleScope(Style), AssetName);
}

FString BiomeContent::GetStyleAssetName(const RunBiomeCatalogue::FStyle& Style)
{
	return FString::Printf(TEXT("DA_%sStyle_%s"), BiomeContentAssetsImpl::GetKindPrefix(Style.Kind), *Style.Name);
}

FString BiomeContent::GetStylePath(const RunBiomeCatalogue::FStyle& Style)
{
	return GetStyleAssetPath(Style, GetStyleAssetName(Style));
}

#endif
