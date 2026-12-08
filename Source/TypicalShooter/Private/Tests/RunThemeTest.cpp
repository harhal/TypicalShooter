// Tests for visual themes (no world): blending a biome's theme with an arena style's (Run R15, R16).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/LevelVisualTheme.h"
#include "Materials/Material.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunThemeBlendTest, "TypicalShooter.Run.Theme.Blend",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRunThemeBlendTest::RunTest(const FString& Parameters)
{
	UMaterial* BiomeWall = NewObject<UMaterial>();
	UMaterial* StyleFloor = NewObject<UMaterial>();

	FLevelVisualTheme Biome;
	Biome.WallMaterial = BiomeWall;
	Biome.bBaseColor = true;
	Biome.BaseColor = FLinearColor(0.2f, 0.2f, 0.2f);
	Biome.bAccentColor = true;
	Biome.AccentColor = FLinearColor(1.f, 0.f, 0.f);
	Biome.bLightTint = true;
	Biome.LightTint = FLinearColor(1.f, 0.9f, 0.8f);

	FLevelVisualTheme Style;
	Style.FloorMaterial = StyleFloor;
	Style.bAccentColor = true;
	Style.AccentColor = FLinearColor(0.f, 0.f, 1.f);
	Style.bEmissiveColor = true;
	Style.EmissiveColor = FLinearColor(0.f, 1.f, 0.f);

	const FLevelVisualTheme Blended = LevelVisualTheme::Blend(Biome, Style, 0.25f);
	TestTrue(TEXT("A material the style sets replaces the biome's"), Blended.FloorMaterial.Get() == StyleFloor);
	TestTrue(TEXT("A material the style leaves keeps the biome's"), Blended.WallMaterial.Get() == BiomeWall);
	TestTrue(TEXT("Unset colour: the biome's"), Blended.bBaseColor && Blended.BaseColor.Equals(Biome.BaseColor));
	TestTrue(TEXT("Both set: blended by the style's weight"), Blended.bAccentColor
		&& Blended.AccentColor.Equals(FLinearColor::LerpUsingHSV(Biome.AccentColor, Style.AccentColor, 0.25f), 0.001f));
	TestTrue(TEXT("Only the style sets it: the style's"), Blended.bEmissiveColor && Blended.EmissiveColor.Equals(Style.EmissiveColor));
	TestTrue(TEXT("Light tint: the biome's (the style has none)"), Blended.bLightTint && Blended.LightTint.Equals(Biome.LightTint));

	const FLevelVisualTheme Full = LevelVisualTheme::Blend(Biome, Style, 1.f);
	TestTrue(TEXT("Weight 1: the style's colour"), Full.AccentColor.Equals(Style.AccentColor, 0.001f));
	const FLevelVisualTheme None = LevelVisualTheme::Blend(Biome, Style, 0.f);
	TestTrue(TEXT("Weight 0: the biome's colour"), None.AccentColor.Equals(Biome.AccentColor, 0.001f));

	TestTrue(TEXT("Material by piece kind: floor"), Blended.GetMaterial(ELevelRoomPieceKind::Floor) == Blended.FloorMaterial);
	TestTrue(TEXT("Material by piece kind: wall"), Blended.GetMaterial(ELevelRoomPieceKind::Wall) == Blended.WallMaterial);
	TestTrue(TEXT("No ramp material"), Blended.GetMaterial(ELevelRoomPieceKind::Ramp).IsNull());
	return true;
}

#endif
