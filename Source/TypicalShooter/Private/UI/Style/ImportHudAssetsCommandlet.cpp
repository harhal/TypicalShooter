#include "UI/Style/ImportHudAssetsCommandlet.h"

#include "TypicalShooter.h"

#if WITH_EDITOR
#include "HudAssetPackages.h"
#include "HudItemIconsStep.h"
#include "HudTextureImport.h"
#include "HudWidgetRestyle.h"
#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "Engine/Texture2D.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Loot/LootRarity.h"
#include "UI/Style/HudStyle.h"
#include "UI/Style/HudStyleSettings.h"

namespace ImportHudAssets
{
	struct FFaceSource
	{
		const TCHAR* File;
		const TCHAR* PackagePath;
	};

	constexpr FFaceSource FontFace =
		{TEXT("SourceArt/Fonts/VT323/VT323-Regular.ttf"), TEXT("/Game/UI/Fonts/Common/Common/Common/FF_VT323_Regular")};

	/** The font has one weight: headings stand out by size and colour. */
	constexpr const TCHAR* Typefaces[] = {TEXT("Regular"), TEXT("Bold")};

	UFontFace* ImportFace(const FFaceSource& Source)
	{
		const FString Filename = FPaths::Combine(FPaths::ProjectDir(), Source.File);
		TArray<uint8> Data;
		if (!FFileHelper::LoadFileToArray(Data, *Filename))
		{
			UE_LOG(LogTypicalShooter, Error, TEXT("ImportHudAssets: cannot read %s"), *Filename);
			return nullptr;
		}
		UFontFace* Face = HudAssetPackages::FindOrCreate<UFontFace>(Source.PackagePath);
		Face->FontFaceData = FFontFaceData::MakeFontFaceData(); // re-import: InitializeFromBulkData wants an empty face
		// Monochrome hinting rasterizes without anti-aliasing: the pixel font stays crisp.
		Face->InitializeFromBulkData(FString(Source.File), EFontHinting::Monochrome, Data.GetData(), Data.Num());
		Face->LoadingPolicy = EFontLoadingPolicy::Inline;
		return HudAssetPackages::Save(*Face) ? Face : nullptr;
	}
}

bool UImportHudAssetsCommandlet::ImportFont()
{
	using namespace ImportHudAssets;
	UFont* Font = HudAssetPackages::FindOrCreate<UFont>(FontPath);
	Font->FontCacheType = EFontCacheType::Runtime;
	UFontFace* Face = ImportFace(FontFace);
	if (!Face)
	{
		return false;
	}
	TArray<FTypefaceEntry>& Entries = Font->GetMutableInternalCompositeFont().DefaultTypeface.Fonts;
	Entries.Reset();
	for (const TCHAR* Typeface : Typefaces)
	{
		FTypefaceEntry& Entry = Entries.Emplace_GetRef(Typeface);
		Entry.Font = FFontData(Face);
	}
	if (!HudAssetPackages::Save(*Font))
	{
		return false;
	}

	UHudStyleSettings* Settings = GetMutableDefault<UHudStyleSettings>();
	Settings->FontFamily = FSoftObjectPath(Font);
	return Settings->TryUpdateDefaultConfigFile();
}

bool UImportHudAssetsCommandlet::ApplyRarityPalette()
{
	struct FRarityColor
	{
		const TCHAR* AssetPath;
		const TCHAR* Hex; // sRGB, Docs/Features/HudStyle.md (rarity scale of the palette)
	};
	static constexpr FRarityColor Rarities[] = {
		{TEXT("/Game/Items/Rarities/Common/Common/Common/DA_Rarity_Common.DA_Rarity_Common"), TEXT("B8BFCC")},
		{TEXT("/Game/Items/Rarities/Common/Common/Common/DA_Rarity_Rare.DA_Rarity_Rare"), TEXT("4F8CFF")},
		{TEXT("/Game/Items/Rarities/Common/Common/Common/DA_Rarity_Epic.DA_Rarity_Epic"), TEXT("B45CFF")},
	};
	bool bOk = true;
	for (const FRarityColor& Entry : Rarities)
	{
		ULootRarity* Rarity = LoadObject<ULootRarity>(nullptr, Entry.AssetPath);
		if (!Rarity)
		{
			UE_LOG(LogTypicalShooter, Error, TEXT("ImportHudAssets: cannot load rarity %s"), Entry.AssetPath);
			bOk = false;
			continue;
		}
		const FLinearColor Color = HudStyle::FromHex(Entry.Hex);
		if (!Rarity->Color.Equals(Color))
		{
			Rarity->Color = Color;
			bOk &= HudAssetPackages::Save(*Rarity);
		}
	}
	return bOk;
}

bool UImportHudAssetsCommandlet::ImportFrame()
{
	UTexture2D* Texture = HudTextureImport::Import(TEXT("SourceArt/UI/T_UI_Frame.png"), FramePath);
	UTexture2D* Seal = HudTextureImport::Import(TEXT("SourceArt/UI/T_UI_CellSeal.png"), CellSealPath);
	if (!Texture || !Seal)
	{
		return false;
	}
	UHudStyleSettings* Settings = GetMutableDefault<UHudStyleSettings>();
	Settings->FrameTexture = FSoftObjectPath(Texture);
	Settings->CellTexture = FSoftObjectPath(Seal);
	return Settings->TryUpdateDefaultConfigFile();
}
#endif

int32 UImportHudAssetsCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
	// Font and frame first: the widget step styles with them.
	return ImportFont() && ImportFrame() && ApplyRarityPalette() && HudItemIconsStep::Run()
		&& HudWidgetRestyle::RestyleAll() ? 0 : 1;
#else
	return 1;
#endif
}
