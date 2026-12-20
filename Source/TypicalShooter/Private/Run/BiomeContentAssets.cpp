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

	const TCHAR* GetKindFolder(const EStyleKind Kind)
	{
		switch (Kind)
		{
		case EStyleKind::Corridor: return TEXT("Corridors");
		case EStyleKind::BigArena:
		case EStyleKind::SmallArena: return TEXT("Arenas");
		case EStyleKind::Shop: return TEXT("Shops");
		case EStyleKind::RewardRoom: return TEXT("RewardRooms");
		default: return TEXT("Elevators");
		}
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

FString BiomeContent::GetStyleFolder(const RunBiomeCatalogue::FStyle& Style)
{
	return FString::Printf(TEXT("/Game/RoomStyles/%s/%s"), BiomeContentAssetsImpl::GetKindFolder(Style.Kind), *Style.Name);
}

FString BiomeContent::GetStyleAssetName(const RunBiomeCatalogue::FStyle& Style)
{
	return FString::Printf(TEXT("DA_%sStyle_%s"), BiomeContentAssetsImpl::GetKindPrefix(Style.Kind), *Style.Name);
}

FString BiomeContent::GetStylePath(const RunBiomeCatalogue::FStyle& Style)
{
	return GetStyleFolder(Style) / GetStyleAssetName(Style);
}

#endif
