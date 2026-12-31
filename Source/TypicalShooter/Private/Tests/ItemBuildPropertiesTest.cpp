// Item properties: limits, format, and the project's own descriptions (ItemUpgrades R9). Pure logic, no world.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameplayTagsManager.h"
#include "Items/ItemTags.h"
#include "Shooting/ShootingTags.h"
#include "ItemBuild/ItemBuildSettings.h"
#include "ItemBuild/ItemBuildTags.h"

namespace ItemBuildPropertiesTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildPropertiesLimitsTest, "TypicalShooter.ItemBuild.Properties.Limits", ItemBuildPropertiesTest::Flags)
bool FItemBuildPropertiesLimitsTest::RunTest(const FString& Parameters)
{
	FItemPropertyInfo Info;
	Info.Min = 5.f;
	TestEqual(TEXT("Not below the minimum"), Info.Clamp(1.f), 5.f);
	TestEqual(TEXT("No maximum unless it is set"), Info.Clamp(1000.f), 1000.f);
	Info.bHasMax = true;
	Info.Max = 10.f;
	TestEqual(TEXT("Not above the maximum"), Info.Clamp(1000.f), 10.f);

	UItemBuildSettings* Settings = NewObject<UItemBuildSettings>();
	Info.Property = ItemBuildTags::Item_Property;
	Settings->Properties = { Info };
	TestEqual(TEXT("Settings clamp by the property's description"), Settings->ClampValue(ItemBuildTags::Item_Property, 1000.f), 10.f);
	TestEqual(TEXT("A property nobody described has no limits"), Settings->ClampValue(ItemBuildTags::Item_Role, -3.f), -3.f);
	TestNull(TEXT("... and no description"), Settings->FindProperty(ItemBuildTags::Item_Role));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildPropertiesFormatTest, "TypicalShooter.ItemBuild.Properties.Format", ItemBuildPropertiesTest::Flags)
bool FItemBuildPropertiesFormatTest::RunTest(const FString& Parameters)
{
	FItemPropertyInfo Info;
	Info.ValueFormat = INVTEXT("{0}/s");
	TestEqual(TEXT("Rounded to whole numbers"), Info.Format(14.6f).ToString(), FString(TEXT("15/s")));
	Info.FractionDigits = 1;
	TestEqual(TEXT("At most the set number of digits"), Info.Format(14.55f + 0.01f).ToString(), FText::Format(INVTEXT("{0}/s"), FText::AsNumber(14.6)).ToString());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildPropertiesDescribedTest, "TypicalShooter.ItemBuild.Properties.EveryTagIsDescribed", ItemBuildPropertiesTest::Flags)
bool FItemBuildPropertiesDescribedTest::RunTest(const FString& Parameters)
{
	const UItemBuildSettings* Settings = GetDefault<UItemBuildSettings>();
	const FGameplayTagContainer Tags = UGameplayTagsManager::Get().RequestGameplayTagChildren(ItemBuildTags::Item_Property);
	TestFalse(TEXT("The project has item properties"), Tags.IsEmpty());
	for (const FGameplayTag& Tag : Tags)
	{
		const FItemPropertyInfo* Info = Settings->FindProperty(Tag);
		if (!TestNotNull(FString::Printf(TEXT("%s is described in the project settings"), *Tag.ToString()), Info))
		{
			continue;
		}
		TestFalse(FString::Printf(TEXT("%s has a name"), *Tag.ToString()), Info->Name.IsEmpty());
		TestTrue(FString::Printf(TEXT("%s shows its number"), *Tag.ToString()), Info->ValueFormat.ToString().Contains(TEXT("{0}")));
	}
	TestFalse(TEXT("The project has upgrade roles"), UGameplayTagsManager::Get().RequestGameplayTagChildren(ItemBuildTags::Item_Role).IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildRolesDescribedTest, "TypicalShooter.ItemBuild.Properties.EveryRoleIsDescribed", ItemBuildPropertiesTest::Flags)
bool FItemBuildRolesDescribedTest::RunTest(const FString& Parameters)
{
	TSet<FLinearColor> Colors;
	for (const FGameplayTag& Role : UGameplayTagsManager::Get().RequestGameplayTagChildren(ItemBuildTags::Item_Role))
	{
		const FItemRoleInfo* Info = GetDefault<UItemBuildSettings>()->FindRole(Role);
		if (TestNotNull(Role.ToString() + TEXT(" is described in the project settings"), Info))
		{
			TestFalse(Role.ToString() + TEXT(" has a name"), Info->Name.IsEmpty());
			TestFalse(Role.ToString() + TEXT(" has a colour of its own"), Colors.Contains(Info->Color));
			Colors.Add(Info->Color);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildTraitsDescribedTest, "TypicalShooter.ItemBuild.Properties.EveryTraitIsDescribed", ItemBuildPropertiesTest::Flags)
bool FItemBuildTraitsDescribedTest::RunTest(const FString& Parameters)
{
	FGameplayTagContainer Traits = UGameplayTagsManager::Get().RequestGameplayTagChildren(ItemBuildTags::Item_Trait);
	Traits.AppendTags(UGameplayTagsManager::Get().RequestGameplayTagChildren(ShootingTags::Damage_Trait));
	TestFalse(TEXT("The project has traits"), Traits.IsEmpty());
	for (const FGameplayTag& Trait : Traits)
	{
		const FItemTraitInfo* Info = GetDefault<UItemBuildSettings>()->FindTrait(Trait);
		TestTrue(Trait.ToString() + TEXT(" is described in words"), Info && !Info->Name.IsEmpty());
	}
	for (const FGameplayTag& Kind : UGameplayTagsManager::Get().RequestGameplayTagChildren(ItemTags::Item_Kind))
	{
		const FItemTagLook* Look = GetDefault<UItemBuildSettings>()->FindLook(Kind);
		TestTrue(Kind.ToString() + TEXT(" has a name"), Look && !Look->Name.IsEmpty());
	}
	return true;
}

#endif
