// Character stats on the inventory screen (InventoryUI R-S5): the component reads the ability system, the presenter
// pushes the sheet on every attribute change, rows are grouped and formatted.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "Shooting/HealthAttributeSet.h"
#include "Stats/CharacterStatsStatusComponent.h"
#include "Tests/ShootingTestFixture.h"
#include "TypicalShooterCharacter.h"
#include "UI/CharacterSheet/CharacterSheetRows.h"
#include "UI/CharacterSheet/CharacterStats_Presenter.h"
#include "UI/Slate/CharacterStatsPanel.h"
#include "UObject/StrongObjectPtr.h"

namespace InventoryCharacterStatsTest
{
	const FCharacterSheetRow* FindRow(const TArray<FCharacterSheetGroup>& Groups, const TCHAR* Group, const TCHAR* Name)
	{
		for (const FCharacterSheetGroup& Candidate : Groups)
		{
			if (Candidate.Title.ToString() == Group)
			{
				return Candidate.Rows.FindByPredicate([Name](const FCharacterSheetRow& Row) { return Row.Name.ToString() == Name; });
			}
		}
		return nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryCharacterStatsTest, "TypicalShooter.Inventory.UI.CharacterStats", ShootingTest::Flags)
bool FInventoryCharacterStatsTest::RunTest(const FString& Parameters)
{
	using namespace InventoryCharacterStatsTest;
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

	auto Expect = [&](const TCHAR* Group, const TCHAR* Name, const TCHAR* Value, const bool bZero)
	{
		const FCharacterSheetRow* Row = FindRow(View->GetGroups(), Group, Name);
		if (TestNotNull(FString::Printf(TEXT("%s / %s is shown"), Group, Name), Row))
		{
			TestEqual(FString::Printf(TEXT("%s / %s"), Group, Name), Row->Value.ToString(), FString(Value));
			TestEqual(FString::Printf(TEXT("%s / %s dimmed"), Group, Name), Row->bZero, bZero);
		}
	};
	int32 NumRows = 0;
	for (const FCharacterSheetGroup& Group : View->GetGroups())
	{
		NumRows += Group.Rows.Num();
	}
	TestEqual(TEXT("Health and every stat"), NumRows, 1 + static_cast<int32>(ECharacterStat::Count));
	Expect(TEXT("General"), TEXT("Health"), TEXT("85 / 100"), false);
	Expect(TEXT("Weapon"), TEXT("Damage"), TEXT("0%"), true);

	auto Set = [Asc](const ECharacterStat Stat, const float Value)
	{
		Asc->SetNumericAttributeBase(UCharacterStatsAttributeSet::GetAttribute(Stat), Value);
	};
	Set(ECharacterStat::WeaponDamage, 15.f);
	Set(ECharacterStat::GrenadeCooldown, 10.f);
	Set(ECharacterStat::Armor, 50.f);
	Set(ECharacterStat::ShieldStrength, -20.f);
	Expect(TEXT("Weapon"), TEXT("Damage"), TEXT("+15%"), false);
	Expect(TEXT("Grenade"), TEXT("Cooldown"), TEXT("-10%"), false);
	Expect(TEXT("General"), TEXT("Armor"), TEXT("50 (-33% dmg)"), false);
	Expect(TEXT("Shield"), TEXT("Strength"), TEXT("-20%"), false);

	Asc->SetNumericAttributeBase(UHealthAttributeSet::GetHealthAttribute(), 10.f);
	Expect(TEXT("General"), TEXT("Health"), TEXT("10 / 100"), false);

	Presenter->SetModel(nullptr);
	Expect(TEXT("General"), TEXT("Health"), TEXT("0 / 0"), true);
	TestNotNull(TEXT("The player character has the stats model"),
		GetDefault<ATypicalShooterCharacter>()->FindComponentByClass<UCharacterStatsStatusComponent>());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
