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
	FImage Existing;
	if (Texture->Source.IsValid() && Texture->Source.GetMipImage(Existing, 0) && Existing.SizeX == Image.SizeX
		&& Existing.SizeY == Image.SizeY && Existing.Format == Image.Format && Existing.RawData == Image.RawData)
	{
		return Texture; // unchanged source: keep the asset as is (re-importing would only churn its GUIDs)
	}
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
