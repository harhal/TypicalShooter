// NeoPlasma on a player disables a part of the inventory (IchorAndBomb R21, R23): from the status as authored to the cells.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InventoryComponent.h"
#include "ItemBuild/CellOutage.h"
#include "NeoPlasma/NeoPlasmaTags.h"
#include "NeoPlasma/PlasmedEffect.h"
#include "NeoPlasma/PlasmedOutageComponent.h"
#include "Tests/NeoPlasmaTestFixture.h"

#if WITH_EDITOR
#include "NeoPlasma/NeoPlasmaSettings.h"
#include "Tests/NeoPlasmaNetScene.h"
#endif

namespace IchorOutageTest
{
	TSubclassOf<UPlasmedEffect> LoadStatus()
	{
		const TSubclassOf<ANeoPlasmaCore> Core = NeoPlasmaTest::LoadCoreClass();
		const AEnemyPlasmaPool* Pool = Core ? Cast<AEnemyPlasmaPool>(Core.GetDefaultObject()->Blast.PoolClass.GetDefaultObject()) : nullptr;
		return Pool ? Pool->Status : nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FIchorOutageCellsTest, "TypicalShooter.Ichor.Plasmed.DisablesCellsWhileItHolds", ShootingTest::Flags)
bool FIchorOutageCellsTest::RunTest(const FString& Parameters)
{
	const TSubclassOf<UPlasmedEffect> Status = IchorOutageTest::LoadStatus();
	if (!TestNotNull(TEXT("The pool has a status"), Status.Get()))
	{
		return false;
	}
	const ShootingTest::FWorldFixture F(true);
	AActor* Player = NeoPlasmaTest::SpawnVictim(F, FVector::ZeroVector)->GetOwner();
	UInventoryComponent* Inventory = NewObject<UInventoryComponent>(Player);
	Inventory->SetGridRadius(5);
	Inventory->RegisterComponent();
	NewObject<UPlasmedOutageComponent>(Player)->RegisterComponent();
	F.Tick(0.1f);
	TestTrue(TEXT("Everything works at first"), Inventory->GetDisabledCells().IsEmpty());

	const float Duration = Status.GetDefaultObject()->GetDuration();
	UPlasmedEffect::Give(*Player, Status, nullptr);
	const TArray<FHhAxialCoord> Spot = Inventory->GetDisabledCells();
	TestTrue(FString::Printf(TEXT("A spot is disabled (%d cells)"), Spot.Num()), Spot.Num() >= 4 && Spot.Num() <= 7);
	F.Tick(0.6f * Duration);
	UPlasmedEffect::Give(*Player, Status, nullptr);
	TestTrue(TEXT("Prolonging picks no other one"), Inventory->GetDisabledCells() == Spot);
	F.Tick(0.6f * Duration);
	TestTrue(TEXT("... and holds this one longer"), Inventory->GetDisabledCells() == Spot);
	F.Tick(0.6f * Duration);
	TestTrue(TEXT("With the status it is over"), Inventory->GetDisabledCells().IsEmpty());

	TSet<FHhAxialCoord> Seen;
	for (int32 Time = 0; Time < 12; ++Time)
	{
		UPlasmedEffect::Give(*Player, Status, nullptr);
		Seen.Append(Inventory->GetDisabledCells());
		F.Tick(Duration + 0.2f);
	}
	TestTrue(TEXT("The next time it is somewhere else"), Seen.Num() > 7);
	return true;
}

#if WITH_EDITOR

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FIchorOutageNetTest, "TypicalShooter.Ichor.Plasmed.Replicates", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FIchorOutageNetTest::RunTest(const FString& Parameters)
{
	using namespace NeoPlasmaNetTest;
	const TSharedRef<FNetScene> Scene = Start(this);
	const TSharedRef<TArray<FHhAxialCoord>> Spot = MakeShared<TArray<FHhAxialCoord>>();
	const auto Hold = [Scene]() { UPlasmedEffect::Give(*Scene->Carrier(FNetScene::Server()), IchorOutageTest::LoadStatus(), nullptr); };
	/** The same spot, the tag and the look of it on the copy of the player in World. */
	const auto Sees = [Scene, Spot](const UWorld* World)
	{
		const APawn* Pawn = Scene->Carrier(World);
		const UInventoryComponent* Inventory = Pawn ? Pawn->FindComponentByClass<UInventoryComponent>() : nullptr;
		const UAbilitySystemComponent* Asc = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(const_cast<APawn*>(Pawn));
		const bool bTag = Asc && Asc->HasMatchingGameplayTag(NeoPlasmaTags::State_Plasmed);
		const bool bSpot = Inventory && Inventory->GetDisabledCells() == *Spot;
		const ACharacter* Body = Cast<ACharacter>(Pawn);
		const bool bLook = Body && (Body->GetMesh()->GetOverlayMaterial() != nullptr) == bTag;
		Scene->Missing = FString::Printf(TEXT("%s: player %d, tag %d, spot %d, look %d"), *World->GetName(), Pawn != nullptr, bTag, bSpot, bLook);
		return bTag != Spot->IsEmpty() && bSpot && bLook;
	};
	WaitUntil(this, Scene, TEXT("The client's player is plasmed"), 5.0, [Scene, Spot, Hold]()
	{
		if (!Scene->FindCarrier())
		{
			return false;
		}
		Hold();
		*Spot = Scene->Carrier(FNetScene::Server())->FindComponentByClass<UInventoryComponent>()->GetDisabledCells();
		return !Spot->IsEmpty();
	});
	WaitUntil(this, Scene, TEXT("Both see it"), 5.0, [Scene, Hold, Sees]() { Hold(); return Scene->Everybody(Sees); });
	WaitUntil(this, Scene, TEXT("A third player joins"), 1.0, []() { GEditor->RequestLateJoin(); return true; });
	WaitUntil(this, Scene, TEXT("The third player is in"), 40.0, [Hold]() { Hold(); return FNetScene::Clients().Num() == 2; });
	WaitUntil(this, Scene, TEXT("All three see it"), 10.0, [Scene, Hold, Sees]() { Hold(); return Scene->Everybody(Sees); });
	WaitUntil(this, Scene, TEXT("All three see it end"), 10.0, [Scene, Spot, Sees]() { Spot->Empty(); return Scene->Everybody(Sees); });
	Finish(Scene);
	return true;
}

#endif

#endif
