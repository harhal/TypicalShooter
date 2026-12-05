#include "HudTextureImport.h"

#if WITH_EDITOR

#include "TypicalShooter.h"
#include "HudAssetPackages.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"

UTexture2D* HudTextureImport::Import(const TCHAR* SourceFile, const TCHAR* PackagePath)
{
	const FString Filename = FPaths::Combine(FPaths::ProjectDir(), SourceFile);
	FImage Image;
	if (!FImageUtils::LoadImage(*Filename, Image))
	{
		UE_LOG(LogTypicalShooter, Error, TEXT("ImportHudAssets: cannot read image %s"), *Filename);
		return nullptr;
	}
	UTexture2D* Texture = HudAssetPackages::FindOrCreate<UTexture2D>(PackagePath);
	Texture->PreEditChange(nullptr);
	Texture->Source.Init(Image);
	Texture->CompressionSettings = TC_EditorIcon; // UserInterface2D (RGBA), no block compression artefacts
	Texture->LODGroup = TEXTUREGROUP_UI;
	Texture->MipGenSettings = TMGS_NoMipmaps;
	Texture->Filter = TF_Nearest;
	Texture->NeverStream = true;
	Texture->SRGB = true;
	Texture->PostEditChange();
	return HudAssetPackages::Save(*Texture) ? Texture : nullptr;
}

#endif
