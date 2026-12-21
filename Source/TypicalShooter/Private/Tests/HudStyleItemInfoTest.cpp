// Tests for the item info panel and rarity colours in the HUD style (Docs/Features/HudStyle.md R2, R5).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Loot/LootRarity.h"
#include "SlateTreeTestUtils.h"
#include "UI/Slate/InventoryItemInfo.h"
#include "UI/Style/HudColors.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/Text/STextBlock.h"

namespace HudStyleItemInfoTest
{
	FString Hex(const FLinearColor& Color)
	{
		return Color.ToFColorSRGB().ToHex().Left(6);
	}

	void CheckRarity(FAutomationTestBase& Test, const TCHAR* AssetPath, const TCHAR* ExpectedHex)
	{
		const ULootRarity* Rarity = LoadObject<ULootRarity>(nullptr, AssetPath);
		if (Test.TestNotNull(FString::Printf(TEXT("%s loads"), AssetPath), Rarity))
		{
			Test.TestEqual(FString::Printf(TEXT("%s colour"), AssetPath), Hex(Rarity->Color), FString(ExpectedHex));
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHudStyleItemInfoTest, "TypicalShooter.HudStyle.ItemInfo",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHudStyleItemInfoTest::RunTest(const FString& Parameters)
{
	using namespace HudStyleItemInfoTest;
	TestEqual(TEXT("Reached step: player colour"), HudColors::ForPowerStep(true), HudStyle::Color(EHudColor::Player));
	TestEqual(TEXT("Pending step: dim"), HudColors::ForPowerStep(false), HudStyle::Color(EHudColor::TextDim));
	TestEqual(TEXT("Curse: danger"), HudColors::ForCurse(), HudStyle::Color(EHudColor::Danger));

	const TSharedRef<SInventoryItemInfo> Info = SNew(SInventoryItemInfo);
	TArray<TSharedRef<SWidget>> Texts;
	SlateTreeTestUtils::CollectOfType(Info, TEXT("STextBlock"), Texts);
	if (TestTrue(TEXT("Name, rarity and description texts"), Texts.Num() >= 3))
	{
		const auto FontOf = [&Texts](const int32 Index) { return StaticCastSharedRef<STextBlock>(Texts[Index])->GetFont(); };
		TestEqual(TEXT("Name: heading font"), FontOf(0).FontObject.Get(), HudStyle::Font(EHudFont::Heading).FontObject.Get());
		TestEqual(TEXT("Name: heading size"), FontOf(0).Size, HudStyle::Font(EHudFont::Heading).Size);
		TestEqual(TEXT("Rarity: small size"), FontOf(1).Size, HudStyle::Font(EHudFont::Small).Size);
		TestEqual(TEXT("Description: body size (U1)"), FontOf(2).Size, HudStyle::Font(EHudFont::Body).Size);
	}
	TestEqual(TEXT("No rarity: text colour"), Info->GetNameColor(), HudStyle::Color(EHudColor::Text));

	CheckRarity(*this, TEXT("/Game/Items/Rarities/Common/Common/Common/DA_Rarity_Common.DA_Rarity_Common"), TEXT("B8BFCC"));
	CheckRarity(*this, TEXT("/Game/Items/Rarities/Common/Common/Common/DA_Rarity_Rare.DA_Rarity_Rare"), TEXT("4F8CFF"));
	CheckRarity(*this, TEXT("/Game/Items/Rarities/Common/Common/Common/DA_Rarity_Epic.DA_Rarity_Epic"), TEXT("B45CFF"));
	return true;
}

#endif
