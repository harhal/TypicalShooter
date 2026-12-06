#include "HudAssetPackages.h"

#if WITH_EDITOR

#include "TypicalShooter.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

UObject* HudAssetPackages::FindOrCreate(const FString& PackagePath, UClass* Class)
{
	UPackage* Package = CreatePackage(*PackagePath);
	Package->FullyLoad();
	const FString AssetName = FPackageName::GetLongPackageAssetName(PackagePath);
	if (UObject* Existing = StaticFindObject(Class, Package, *AssetName))
	{
		return Existing;
	}
	UObject* Asset = NewObject<UObject>(Package, Class, *AssetName, RF_Public | RF_Standalone | RF_Transactional);
	FAssetRegistryModule::AssetCreated(Asset);
	return Asset;
}

bool HudAssetPackages::Save(UObject& Asset)
{
	UPackage* Package = Asset.GetPackage();
	Package->MarkPackageDirty();
	const FString Filename = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
	FSavePackageArgs SaveArgs;
	SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
	if (!UPackage::SavePackage(Package, &Asset, *Filename, SaveArgs))
	{
		UE_LOG(LogTypicalShooter, Error, TEXT("ImportHudAssets: could not save %s"), *Filename);
		return false;
	}
	UE_LOG(LogTypicalShooter, Display, TEXT("ImportHudAssets: saved %s"), *Filename);
	return true;
}

bool HudAssetPackages::SavePackage(UPackage& Package)
{
	Package.MarkPackageDirty();
	const FString Filename = FPackageName::LongPackageNameToFilename(Package.GetName(), FPackageName::GetAssetPackageExtension());
	FSavePackageArgs SaveArgs;
	SaveArgs.TopLevelFlags = RF_Standalone;
	if (!UPackage::SavePackage(&Package, nullptr, *Filename, SaveArgs))
	{
		UE_LOG(LogTypicalShooter, Error, TEXT("ImportHudAssets: could not save %s"), *Filename);
		return false;
	}
	UE_LOG(LogTypicalShooter, Display, TEXT("ImportHudAssets: saved %s"), *Filename);
	return true;
}

#endif
