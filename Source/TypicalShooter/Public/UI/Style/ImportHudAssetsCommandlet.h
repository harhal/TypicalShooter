// Editor commandlet that (re)imports the HUD style's source art from SourceArt/ into Content/UI, so the assets stay
// reproducible:
//   UnrealEditor-Cmd.exe <uproject> -run=ImportHudAssets -unattended -nopause
// Fonts: SourceArt/Fonts/Handjet/Handjet-{Regular,Bold}.ttf -> FF_Handjet_* font faces (monochrome hinting = crisp
// pixels, data inline) + composite font F_Handjet, which becomes UHudStyleSettings::FontFamily.
// Widgets: text blocks of the HUD / inventory widget blueprints get the style's fonts and colours (HudWidgetRestyle).

#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "ImportHudAssetsCommandlet.generated.h"

class UFont;

UCLASS()
class TYPICALSHOOTER_API UImportHudAssetsCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	static constexpr const TCHAR* FontPath = TEXT("/Game/UI/Fonts/F_Handjet");

	virtual int32 Main(const FString& Params) override;

#if WITH_EDITOR
private:
	/** Imports the font faces, builds the composite font and points the HUD style at it. */
	static bool ImportFont();
#endif
};
