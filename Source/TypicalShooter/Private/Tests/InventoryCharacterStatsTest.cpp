// Character stats on the inventory screen (InventoryUI R-S5): the component reads the ability system, the presenter
// pushes the sheet on every attribute change, rows are formatted.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "Shooting/HealthAttributeSet.h"
#include "Stats/CharacterStatsAttributeSet.h"
#include "Stats/CharacterStatsStatusComponent.h"
#include "Tests/ShootingTestFixture.h"
#include "TypicalShooterCharacter.h"
#include "UI/CharacterSheet/CharacterSheetRows.h"
#include "UI/CharacterSheet/CharacterStats_Presenter.h"
#include "UI/Slate/CharacterStatsPanel.h"
#include "UObject/StrongObjectPtr.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryCharacterStatsTest, "TypicalShooter.Inventory.UI.CharacterStats", ShootingTest::Flags)
bool FInventoryCharacterStatsTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	UAbilitySystemComponent* Asc = F.SpawnWithComponent<UAbilitySystemComponent>();
	AActor* Actor = Asc->GetOwner();
	Asc->InitAbilityActorInfo(Actor, Actor);
	Asc->AddSpawnedAttribute(NewObject<UHealthAttributeSet>(Actor));
	Asc->AddSpawnedAttribute(NewObject<UCharacterStatsAttributeSet>(Actor));
	Asc->SetNumericAttributeBase(UHealthAttributeSet::GetMaxHealthAttribute(), 100.f);
	Asc->SetNumericAttributeBase(UHealthAttributeSet::GetHealthAttribute(), 84.2f);
	UCharacterStatsStatusComponent* Status = NewObject<UCharacterStatsStatusComponent>(Actor);
	Status->RegisterComponent();

	const TSharedRef<SCharacterStatsPanel> View = SNew(SCharacterStatsPanel);
	const TStrongObjectPtr<UCharacterStats_Presenter> Presenter(NewObject<UCharacterStats_Presenter>());
	Presenter->SetView(View);
	Presenter->SetModel(Status);

	auto Expect = [&](const TCHAR* Name, const TCHAR* Value, const bool bZero)
	{
		const FCharacterSheetRow* Row = View->GetRows().FindByPredicate([Name](const FCharacterSheetRow& Each) { return Each.Name.ToString() == Name; });
		if (TestNotNull(FString::Printf(TEXT("%s is shown"), Name), Row))
		{
			TestEqual(Name, Row->Value.ToString(), FString(Value));
			TestEqual(FString::Printf(TEXT("%s dimmed"), Name), Row->bZero, bZero);
		}
	};
	Expect(TEXT("Health"), TEXT("85 / 100"), false);
	Expect(TEXT("Armor"), TEXT("0"), true);

	Asc->SetNumericAttributeBase(UCharacterStatsAttributeSet::GetArmorAttribute(), 50.f);
	Expect(TEXT("Armor"), TEXT("50 (-33% dmg)"), false);
	Asc->SetNumericAttributeBase(UHealthAttributeSet::GetHealthAttribute(), 10.f);
	Expect(TEXT("Health"), TEXT("10 / 100"), false);

	Presenter->SetModel(nullptr);
	Expect(TEXT("Health"), TEXT("0 / 0"), true);
	TestNotNull(TEXT("The player character has the stats model"),
		GetDefault<ATypicalShooterCharacter>()->FindComponentByClass<UCharacterStatsStatusComponent>());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
