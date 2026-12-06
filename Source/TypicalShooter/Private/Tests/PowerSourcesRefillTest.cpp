// Source refill (power sources R3, R4a, R5): an emptied source in the character's inventory takes its resource at once,
// stays off for its refill time and comes back full; lacking the resource it waits. Pain converter: % of max health.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "PowerGrid/PowerSourceRefillComponent.h"
#include "Shooting/HealthAttributeSet.h"
#include "Tests/PowerGridTestFixture.h"
#include "TypicalShooterCharacter.h"

namespace PowerSourcesRefillTest
{
	FInventoryItemManifest PainConverter(const int32 Capacity, const float HealthPercent, const float RefillTime)
	{
		FInventoryItemManifest Result = PowerGridTest::Manifest(EPowerItemType::Source);
		FPowerSourceParams& Source = Result.Fragments[0].GetMutable<FPowerGrid_ItemFragment>().Source;
		Source.Capacity = Capacity;
		Source.Refill = EPowerSourceRefill::Pain;
		Source.HealthCostPercent = HealthPercent;
		Source.RefillTime = RefillTime;
		return Result;
	}

	struct FRefillFixture : PowerGridTest::FArmed
	{
		UPowerGridComponent* Grid = nullptr;
		UPowerSourceRefillComponent* Refill = nullptr;

		explicit FRefillFixture(const ShootingTest::FWorldFixture& F) : FArmed(F)
		{
			Asc->AddSpawnedAttribute(NewObject<UHealthAttributeSet>(Character));
			Asc->SetNumericAttributeBase(UHealthAttributeSet::GetMaxHealthAttribute(), 100.f);
			SetHealth(100.f);
			Refill = NewObject<UPowerSourceRefillComponent>(Character);
			Refill->RegisterComponent();
			Grid = Character->FindComponentByClass<UPowerGridComponent>();
		}

		float Health() const { return Asc->GetNumericAttribute(UHealthAttributeSet::GetHealthAttribute()); }
		void SetHealth(const float Value) const { Asc->SetNumericAttributeBase(UHealthAttributeSet::GetHealthAttribute(), Value); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesRefillPainTest, "TypicalShooter.PowerSources.Refill.Pain", ShootingTest::Flags)
bool FPowerSourcesRefillPainTest::RunTest(const FString& Parameters)
{
	using namespace PowerSourcesRefillTest;
	const ShootingTest::FWorldFixture F(true);
	const FRefillFixture A(F);
	UInventoryItem* Source = A.Inventory->AddItem(PainConverter(3, 25.f, 1.f), FHhAxialCoord(0, 0));
	TestFalse(TEXT("A full source does not refill"), A.Refill->IsRefilling(Source));
	TestEqual(TEXT("... and takes nothing"), A.Health(), 100.f);

	Source->SetCharge(1);
	TestFalse(TEXT("A source with charges left does not refill (R3: no top-up)"), A.Refill->IsRefilling(Source));

	Source->SetCharge(0);
	TestTrue(TEXT("Emptied, it starts refilling at once (R3)"), A.Refill->IsRefilling(Source));
	TestEqual(TEXT("The pain converter takes 25% of max health (R4a)"), A.Health(), 75.f);
	TestFalse(TEXT("Off while refilling (R3)"), A.Grid->IsItemPowered(Source));
	F.Tick(0.5f);
	TestEqual(TEXT("Still empty halfway"), Source->GetCharge(), 0);
	F.Tick(0.6f);
	TestEqual(TEXT("After the refill time it is full"), Source->GetCharge(), 3);
	TestTrue(TEXT("... and works"), A.Grid->IsItemPowered(Source));
	TestFalse(TEXT("... and the refill is over"), A.Refill->IsRefilling(Source));
	TestEqual(TEXT("Health was taken once"), A.Health(), 75.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesRefillPainWaitsTest, "TypicalShooter.PowerSources.Refill.PainWaits", ShootingTest::Flags)
bool FPowerSourcesRefillPainWaitsTest::RunTest(const FString& Parameters)
{
	using namespace PowerSourcesRefillTest;
	const ShootingTest::FWorldFixture F(true);
	const FRefillFixture A(F);
	UInventoryItem* Source = A.Inventory->AddItem(PainConverter(2, 25.f, 1.f), FHhAxialCoord(0, 0));

	A.SetHealth(25.f);
	Source->SetCharge(0);
	TestFalse(TEXT("It never kills: 25 of 25 health is not enough (R4a)"), A.Refill->IsRefilling(Source));
	TestTrue(TEXT("... it waits for the resource (R3)"), A.Refill->IsWaiting(Source));
	TestEqual(TEXT("... taking nothing"), A.Health(), 25.f);

	A.SetHealth(40.f);
	TestTrue(TEXT("Once health suffices it starts by itself"), A.Refill->IsRefilling(Source));
	TestFalse(TEXT("... no longer waiting"), A.Refill->IsWaiting(Source));
	TestEqual(TEXT("... taking its share"), A.Health(), 15.f);
	F.Tick(1.1f);
	TestEqual(TEXT("Full"), Source->GetCharge(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesRefillInventoryTest, "TypicalShooter.PowerSources.Refill.OnlyInCharacterInventory", ShootingTest::Flags)
bool FPowerSourcesRefillInventoryTest::RunTest(const FString& Parameters)
{
	using namespace PowerSourcesRefillTest;
	const ShootingTest::FWorldFixture F(true);
	const FRefillFixture A(F);
	UInventoryComponent* Container = NewObject<UInventoryComponent>(F.World->SpawnActor<AActor>());
	Container->RegisterComponent();
	UInventoryItem* Source = A.Inventory->AddItem(PainConverter(2, 10.f, 1.f), FHhAxialCoord(0, 0));

	Source->SetCharge(0);
	TestTrue(TEXT("Refilling"), A.Refill->IsRefilling(Source));
	A.Inventory->TransferItem(Source, Container, FHhAxialCoord(0, 0));
	F.Tick(1.1f);
	UInventoryItem* Stored = Container->GetItemAt(FHhAxialCoord(0, 0));
	TestEqual(TEXT("Moved out mid-refill: the refill is cancelled, the source stays empty (R5)"), Stored ? Stored->GetCharge() : -1, 0);
	TestEqual(TEXT("Health taken for it is not returned"), A.Health(), 90.f);

	Container->TransferItem(Stored, A.Inventory, FHhAxialCoord(1, 0));
	UInventoryItem* Back = A.Inventory->GetItemAt(FHhAxialCoord(1, 0));
	TestTrue(TEXT("Back in the character's inventory, an empty source refills"), Back && A.Refill->IsRefilling(Back));
	TestEqual(TEXT("... paying again"), A.Health(), 80.f);

	FInventoryItemManifest Plain = PowerGridTest::Manifest(EPowerItemType::Source);
	Plain.Fragments[0].GetMutable<FPowerGrid_ItemFragment>().Source.Capacity = 2;
	UInventoryItem* Never = A.Inventory->AddItem(Plain, FHhAxialCoord(-1, 0));
	Never->SetCharge(0);
	TestFalse(TEXT("A source without a refill kind never refills"), A.Refill->IsRefilling(Never) || A.Refill->IsWaiting(Never));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesRefillOnCharacterTest, "TypicalShooter.PowerSources.Refill.OnCharacter", ShootingTest::Flags)
bool FPowerSourcesRefillOnCharacterTest::RunTest(const FString& Parameters)
{
	TestNotNull(TEXT("The character refills its sources"), GetDefault<ATypicalShooterCharacter>()->FindComponentByClass<UPowerSourceRefillComponent>());
	return true;
}

#endif
