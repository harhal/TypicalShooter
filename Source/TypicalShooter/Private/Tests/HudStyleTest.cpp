// Tests for the HUD style settings (Docs/Features/HudStyle.md R1, R2).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "UI/Style/HudStyle.h"

namespace HudStyleTest
{
	FString Hex(const FLinearColor& Color)
	{
		return Color.ToFColorSRGB().ToHex().Left(6);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHudStyleDefaultsTest, "TypicalShooter.HudStyle.Defaults",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHudStyleDefaultsTest::RunTest(const FString& Parameters)
{
	// The shipped defaults (constructor + DefaultGame.ini) must keep the art direction palette.
	const UHudStyleSettings& Fresh = *NewObject<UHudStyleSettings>(GetTransientPackage(), NAME_None, RF_Transient);

	TestEqual(TEXT("Player is cyan"), HudStyleTest::Hex(Fresh.GetColor(EHudColor::Player)), FString(TEXT("3EE8E0")));
	TestEqual(TEXT("Interactive is gold"), HudStyleTest::Hex(Fresh.GetColor(EHudColor::Interactive)), FString(TEXT("FFC83D")));
	TestEqual(TEXT("Danger is red"), HudStyleTest::Hex(Fresh.GetColor(EHudColor::Danger)), FString(TEXT("FF3B3B")));
	TestEqual(TEXT("Panel is dark"), HudStyleTest::Hex(Fresh.GetColor(EHudColor::Panel)), FString(TEXT("151925")));
	TestTrue(TEXT("Text is brighter than the panel"),
		Fresh.GetColor(EHudColor::Text).GetLuminance() > Fresh.GetColor(EHudColor::Panel).GetLuminance() + 0.5f);

	for (const EHudFont Role : {EHudFont::Tiny, EHudFont::Small, EHudFont::Body, EHudFont::Heading, EHudFont::Counter})
	{
		const float Pixels = Fresh.GetFontRole(Role).Size / Fresh.FontGridSize;
		TestTrue(FString::Printf(TEXT("Role %d: whole screen pixels per font pixel"), int32(Role)), FMath::IsNearlyEqual(Pixels, FMath::RoundToFloat(Pixels), 0.001f));
	}
	// Two steps of the pixel font's grid serve both: small text differs by its outline.
	TestTrue(TEXT("Small <= Body"), Fresh.GetFontRole(EHudFont::Small).Size <= Fresh.GetFontRole(EHudFont::Body).Size);
	TestTrue(TEXT("Body < Heading"), Fresh.GetFontRole(EHudFont::Body).Size < Fresh.GetFontRole(EHudFont::Heading).Size);
	TestTrue(TEXT("Heading < Counter"), Fresh.GetFontRole(EHudFont::Heading).Size < Fresh.GetFontRole(EHudFont::Counter).Size);

	TestEqual(TEXT("HudStyle::Color reads the settings"), HudStyle::Color(EHudColor::Player), HudStyle::Get().Player);
	const FSlateFontInfo Body = HudStyle::Font(EHudFont::Body);
	TestTrue(TEXT("Body font is usable"), Body.HasValidFont());
	TestEqual(TEXT("Body font size comes from the settings"), Body.Size, HudStyle::Get().Body.Size);
	return true;
}

#endif
