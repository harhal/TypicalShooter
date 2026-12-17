// Tests for the HUD pixel font (Docs/Features/HudStyle.md R3): the style points to the imported VT323 font, which has
// Regular / Bold typefaces (one face: the font has a single weight) with monochrome hinting (crisp pixels), and HudStyle::Font hands it out per role.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "UI/Style/HudStyle.h"

namespace HudStyleFontTest
{
	const UFontFace* FindFace(const UFont& Font, const FName Typeface)
	{
		for (const FTypefaceEntry& Entry : Font.GetCompositeFont()->DefaultTypeface.Fonts)
		{
			if (Entry.Name == Typeface)
			{
				return Cast<UFontFace>(Entry.Font.GetFontFaceAsset());
			}
		}
		return nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHudStyleFontTest, "TypicalShooter.HudStyle.Font",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHudStyleFontTest::RunTest(const FString& Parameters)
{
	const UFont* Font = Cast<UFont>(HudStyle::Get().FontFamily.TryLoad());
	if (!TestNotNull(TEXT("The style's font family is a loadable UFont"), Font))
	{
		return false;
	}
	TestEqual(TEXT("The chosen font"), Font->GetName(), FString(TEXT("F_VT323")));
	TestEqual(TEXT("Runtime font cache"), Font->FontCacheType, EFontCacheType::Runtime);

	for (const TCHAR* Typeface : { TEXT("Regular"), TEXT("Bold") })
	{
		const UFontFace* Face = HudStyleFontTest::FindFace(*Font, Typeface);
		if (TestNotNull(FString::Printf(TEXT("%s face"), Typeface), Face))
		{
			TestEqual(FString::Printf(TEXT("%s: monochrome hinting"), Typeface), Face->Hinting, EFontHinting::Monochrome);
			TestEqual(FString::Printf(TEXT("%s: data inside the asset"), Typeface), Face->LoadingPolicy, EFontLoadingPolicy::Inline);
			TestTrue(FString::Printf(TEXT("%s: has font data"), Typeface), Face->FontFaceData->HasData());
		}
	}

	const FSlateFontInfo Heading = HudStyle::Font(EHudFont::Heading);
	TestEqual(TEXT("HudStyle::Font uses the font family"), Heading.FontObject.Get(), static_cast<const UObject*>(Font));
	TestEqual(TEXT("Heading typeface from the role"), Heading.TypefaceFontName, HudStyle::Get().Heading.Typeface);
	return true;
}

#endif
