// Editor-only helpers for generated HUD assets (ImportHudAssets commandlet): find-or-create an asset in its own package
// and save it.

#pragma once

#include "CoreMinimal.h"

#if WITH_EDITOR

namespace HudAssetPackages
{
	/** The asset named after the package's last segment, created (and registered) if it does not exist yet. */
	UObject* FindOrCreate(const FString& PackagePath, UClass* Class);

	template <typename T>
	T* FindOrCreate(const FString& PackagePath)
	{
		return CastChecked<T>(FindOrCreate(PackagePath, T::StaticClass()));
	}

	/** Saves the asset's package to its .uasset file. */
	bool Save(UObject& Asset);

	/** Saves a package without a single asset object (e.g. a One File Per Actor external actor package). */
	bool SavePackage(UPackage& Package);
}

#endif
