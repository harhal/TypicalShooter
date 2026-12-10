// Tests for theme materials by tile role (LevelTiles R4): every role has its own, unset ones fall back to the old five.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/LevelVisualTheme.h"
#include "Materials/Material.h"

namespace LevelTilesThemeTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	const ELevelTileRole AllRoles[] = {ELevelTileRole::Floor, ELevelTileRole::Ramp, ELevelTileRole::Wall, ELevelTileRole::Doorway,
		ELevelTileRole::Stripe, ELevelTileRole::DoorStripe, ELevelTileRole::Chamfer, ELevelTileRole::Railing, ELevelTileRole::Grate,
		ELevelTileRole::Niche};

	TSoftObjectPtr<UMaterialInterface>& GetField(FLevelVisualTheme& Theme, const ELevelTileRole Role)
	{
		switch (Role)
		{
		case ELevelTileRole::Floor: return Theme.FloorMaterial;
		case ELevelTileRole::Ramp: return Theme.RampMaterial;
		case ELevelTileRole::Wall: return Theme.WallMaterial;
		case ELevelTileRole::Doorway: return Theme.DoorwayMaterial;
		case ELevelTileRole::Stripe: return Theme.StripeMaterial;
		case ELevelTileRole::DoorStripe: return Theme.DoorStripeMaterial;
		case ELevelTileRole::Chamfer: return Theme.ChamferMaterial;
		case ELevelTileRole::Railing: return Theme.RailingMaterial;
		case ELevelTileRole::Grate: return Theme.GrateMaterial;
		default: return Theme.NicheMaterial;
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesThemeMaterialPerRoleTest, "TypicalShooter.LevelTiles.ThemeMaterialPerRole", LevelTilesThemeTest::Flags)
bool FLevelTilesThemeMaterialPerRoleTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesThemeTest;
	FLevelVisualTheme Theme;
	TMap<ELevelTileRole, UMaterial*> Materials;
	for (const ELevelTileRole Role : AllRoles)
	{
		UMaterial* Material = NewObject<UMaterial>();
		Materials.Add(Role, Material);
		GetField(Theme, Role) = Material;
	}
	for (const ELevelTileRole Role : AllRoles)
	{
		TestTrue(FString::Printf(TEXT("Own material of role %d"), static_cast<int32>(Role)), Theme.GetMaterial(Role).Get() == Materials[Role]);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesThemeMaterialFallbackTest, "TypicalShooter.LevelTiles.ThemeMaterialFallback", LevelTilesThemeTest::Flags)
bool FLevelTilesThemeMaterialFallbackTest::RunTest(const FString& Parameters)
{
	FLevelVisualTheme Theme;
	UMaterial* Floor = NewObject<UMaterial>();
	UMaterial* Wall = NewObject<UMaterial>();
	UMaterial* Stripe = NewObject<UMaterial>();
	Theme.FloorMaterial = Floor;
	Theme.WallMaterial = Wall;
	Theme.StripeMaterial = Stripe;
	TestTrue(TEXT("Door stripe: the stripe's"), Theme.GetMaterial(ELevelTileRole::DoorStripe).Get() == Stripe);
	TestTrue(TEXT("Chamfer: the wall's"), Theme.GetMaterial(ELevelTileRole::Chamfer).Get() == Wall);
	TestTrue(TEXT("Railing: the wall's"), Theme.GetMaterial(ELevelTileRole::Railing).Get() == Wall);
	TestTrue(TEXT("Grate: the floor's"), Theme.GetMaterial(ELevelTileRole::Grate).Get() == Floor);
	TestTrue(TEXT("Niche: none (keeps its own)"), Theme.GetMaterial(ELevelTileRole::Niche).IsNull());
	TestTrue(TEXT("Ramp: none"), Theme.GetMaterial(ELevelTileRole::Ramp).IsNull());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesThemeBlendRolesTest, "TypicalShooter.LevelTiles.ThemeBlendRoles", LevelTilesThemeTest::Flags)
bool FLevelTilesThemeBlendRolesTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesThemeTest;
	FLevelVisualTheme Base, Style;
	for (const ELevelTileRole Role : AllRoles)
	{
		GetField(Base, Role) = NewObject<UMaterial>();
	}
	UMaterial* Chamfer = NewObject<UMaterial>();
	Style.ChamferMaterial = Chamfer;
	const FLevelVisualTheme Blended = LevelVisualTheme::Blend(Base, Style, 0.5f);
	for (const ELevelTileRole Role : AllRoles)
	{
		const UMaterialInterface* Expected = Role == ELevelTileRole::Chamfer ? Chamfer : GetField(Base, Role).Get();
		TestTrue(FString::Printf(TEXT("Blended material of role %d"), static_cast<int32>(Role)), Blended.GetMaterial(Role).Get() == Expected);
	}
	return true;
}

#endif
