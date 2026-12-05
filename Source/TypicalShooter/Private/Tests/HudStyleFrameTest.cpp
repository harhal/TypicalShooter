// Tests for the pixel panel frame (Docs/Features/HudStyle.md R4, R5): the frame texture is imported crisp (nearest, no
// mips), HudStyle::FrameBrush is a tinted 9-slice of it, inventory panels / buttons and the HUD counters use it.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Engine/Texture2D.h"
#include "SlateTreeTestUtils.h"
#include "UI/Style/HudStyle.h"
#include "UI/Widget/AmmoCounterWidget.h"
#include "UI/Widget/HealthCounterWidget.h"

namespace HudStyleFrameTest
{
	const UWidgetTree* ArchetypeTree(const TCHAR* ClassPath)
	{
		const UWidgetBlueprintGeneratedClass* Class = LoadObject<UWidgetBlueprintGeneratedClass>(nullptr, ClassPath);
		return Class ? Class->GetWidgetTreeArchetype() : nullptr;
	}

	void CheckFramedRoot(FAutomationTestBase& Test, const TCHAR* ClassPath, const UTexture2D* Texture)
	{
		const UWidgetTree* Tree = ArchetypeTree(ClassPath);
		const UBorder* Root = Tree ? Cast<UBorder>(Tree->RootWidget) : nullptr;
		if (Test.TestNotNull(FString::Printf(TEXT("%s: root is a border"), ClassPath), Root))
		{
			Test.TestEqual(FString::Printf(TEXT("%s: frame texture"), ClassPath), Root->Background.GetResourceObject(), static_cast<UObject*>(const_cast<UTexture2D*>(Texture)));
			Test.TestEqual(FString::Printf(TEXT("%s: frame tint"), ClassPath), Root->Background.TintColor.GetSpecifiedColor(), HudStyle::Color(EHudColor::Frame));
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHudStyleFrameTest, "TypicalShooter.HudStyle.Frame",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHudStyleFrameTest::RunTest(const FString& Parameters)
{
	using namespace HudStyleFrameTest;
	const UTexture2D* Texture = Cast<UTexture2D>(HudStyle::Get().FrameTexture.TryLoad());
	if (!TestNotNull(TEXT("Frame texture is set and loads"), Texture))
	{
		return false;
	}
	TestEqual(TEXT("Nearest filtering"), Texture->Filter.GetValue(), TF_Nearest);
	TestEqual(TEXT("No mips"), Texture->MipGenSettings.GetValue(), TMGS_NoMipmaps);
	TestEqual(TEXT("UI texture group"), Texture->LODGroup.GetValue(), TEXTUREGROUP_UI);

	const FSlateBrush Brush = HudStyle::FrameBrush(EHudColor::Interactive);
	TestEqual(TEXT("Brush texture"), Brush.GetResourceObject(), static_cast<UObject*>(const_cast<UTexture2D*>(Texture)));
	TestEqual(TEXT("9-slice"), Brush.DrawAs.GetValue(), ESlateBrushDrawType::Box);
	TestEqual(TEXT("Slice margin"), Brush.Margin.Left,
		static_cast<float>(HudStyle::Get().FrameSlice) / static_cast<float>(HudStyle::Get().FrameSize));
	TestEqual(TEXT("Brush tint"), Brush.TintColor.GetSpecifiedColor(), HudStyle::Color(EHudColor::Interactive));

	CheckFramedRoot(*this, TEXT("/Game/Inventory/UI/BP_InventoryGrid.BP_InventoryGrid_C"), Texture);
	CheckFramedRoot(*this, TEXT("/Game/Inventory/UI/BP_ContainerGrid.BP_ContainerGrid_C"), Texture);
	CheckFramedRoot(*this, TEXT("/Game/Inventory/UI/BP_ItemInfo.BP_ItemInfo_C"), Texture);

	const UWidgetTree* ContainerTree = ArchetypeTree(TEXT("/Game/Inventory/UI/BP_ContainerGrid.BP_ContainerGrid_C"));
	const UButton* Take = ContainerTree ? Cast<UButton>(ContainerTree->FindWidget(TEXT("Take"))) : nullptr;
	if (TestNotNull(TEXT("Take button"), Take))
	{
		TestEqual(TEXT("Button: frame texture"), Take->GetStyle().Normal.GetResourceObject(), static_cast<UObject*>(const_cast<UTexture2D*>(Texture)));
		TestEqual(TEXT("Button hovered: interactive"), Take->GetStyle().Hovered.TintColor.GetSpecifiedColor(), HudStyle::Color(EHudColor::Interactive));
	}

	TestTrue(TEXT("Health counter sits in a frame"),
		SlateTreeTestUtils::FindFirst<SWidget>(NewObject<UHealthCounterWidget>()->TakeWidget(), TEXT("SBorder")).IsValid());
	TestTrue(TEXT("Ammo counter sits in a frame"),
		SlateTreeTestUtils::FindFirst<SWidget>(NewObject<UAmmoCounterWidget>()->TakeWidget(), TEXT("SBorder")).IsValid());
	return true;
}

#endif
