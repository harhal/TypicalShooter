// Which weapon is in hand (ItemUpgrades R16).

#include "Tests/ItemAbilityFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InputActionValue.h"
#include "Shooting/AttackTypes.h"
#include "Weapons/ActiveWeaponComponent.h"
#include "Weapons/WeaponAbilityComponent.h"
#include "Weapons/WeaponSwitchInputComponent.h"

namespace WeaponSwitchTest
{
	using namespace ItemBuildFixture;

	/** Weapon slots in the centre (a gun built in), on the left and on the right, in this order; a shield slot above. */
	struct FSwitchFixture : FAbilityFixture
	{
		static constexpr int32 Centre = 0;
		static constexpr int32 Left = 1;
		static constexpr int32 Right = 2;
		FItem Gun = FItem(TEXT("Weapon"), {});
		UActiveWeaponComponent* Weapons = nullptr;
		mutable int32 Changes = 0;

		explicit FSwitchFixture(const FItem& Pistol = FItem(TEXT("Weapon"), {})) : FAbilityFixture(Pistol)
		{
			UInventorySlotLayout* Layout = DuplicateObject(Inventory->GetSlotLayout(), GetTransientPackage());
			Layout->Slots.SetNum(1);
			Layout->Slots.Add({ FHhAxialCoord(-3, 0), Role(TEXT("Weapon")) });
			Layout->Slots.Add({ FHhAxialCoord(3, 0), Role(TEXT("Weapon")) });
			Layout->Slots.Add({ FHhAxialCoord(0, -3), Role(TEXT("Shield")) });
			Inventory->SetSlots(Layout, { 0, 1, 2, 3 });
			Weapons = NewObject<UActiveWeaponComponent>(Actor, TEXT("Weapons"));
			Weapons->RegisterComponent();
			Weapons->GetChangedDelegate().AddLambda([this] { ++Changes; });
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponSwitchSelectTest, "TypicalShooter.Weapons.Switch.PicksBySlotOfTheRow", ItemBuildFixture::Flags)
bool FWeaponSwitchSelectTest::RunTest(const FString& Parameters)
{
	using namespace WeaponSwitchTest;
	const FSwitchFixture F;
	TestEqual(TEXT("Left to right, weapons only"), F.Weapons->GetWeaponSlots(), TArray<int32>{ F.Left, F.Centre, F.Right });
	TestEqual(TEXT("The built-in weapon is in hand"), F.Weapons->GetActiveSlot(), F.Centre);
	TestFalse(TEXT("An empty slot can't be taken"), F.Weapons->SelectAt(0));
	TestFalse(TEXT("... nor one that is not there"), F.Weapons->SelectAt(3));

	F.Put(F.Gun, -3, 0);
	TestEqual(TEXT("A weapon put into another slot stays there"), F.Weapons->GetActiveSlot(), F.Centre);
	TestTrue(TEXT("The first of the row is taken"), F.Weapons->SelectAt(0));
	TestEqual(TEXT("... it is the left slot"), F.Weapons->GetActiveSlot(), F.Left);
	TestEqual(TEXT("... which is told once"), F.Changes, 1);
	TestTrue(TEXT("Taken again it is no failure"), F.Weapons->SelectAt(0));
	TestEqual(TEXT("... and no change"), F.Changes, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponSwitchStepTest, "TypicalShooter.Weapons.Switch.StepSkipsEmptySlots", ItemBuildFixture::Flags)
bool FWeaponSwitchStepTest::RunTest(const FString& Parameters)
{
	using namespace WeaponSwitchTest;
	const FSwitchFixture F;
	TestFalse(TEXT("Nowhere to go with one weapon"), F.Weapons->Step(1));
	F.Put(F.Gun, -3, 0);
	TestTrue(TEXT("The right slot is empty: round to the left one"), F.Weapons->Step(1));
	TestEqual(TEXT("... it is in hand"), F.Weapons->GetActiveSlot(), F.Left);
	F.Put(F.Gun, 3, 0);
	F.Weapons->Step(-1);
	TestEqual(TEXT("Back over the edge"), F.Weapons->GetActiveSlot(), F.Right);
	F.Weapons->Step(-1);
	TestEqual(TEXT("... and one to the left"), F.Weapons->GetActiveSlot(), F.Centre);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponSwitchRemovedTest, "TypicalShooter.Weapons.Switch.RemovedGivesWayToTheBuiltIn", ItemBuildFixture::Flags)
bool FWeaponSwitchRemovedTest::RunTest(const FString& Parameters)
{
	using namespace WeaponSwitchTest;
	const FSwitchFixture F;
	UInventoryItem* Gun = F.Put(F.Gun, 3, 0);
	F.Put(F.Gun, -3, 0);
	F.Weapons->SelectAt(2);
	F.Inventory->MoveItem(Gun, FHhAxialCoord(1, 1));
	TestEqual(TEXT("The centre, not the nearest or the leftmost"), F.Weapons->GetActiveSlot(), F.Centre);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponSwitchKeysTest, "TypicalShooter.Weapons.Switch.KeysPickAndWheelSteps", ItemBuildFixture::Flags)
bool FWeaponSwitchKeysTest::RunTest(const FString& Parameters)
{
	using namespace WeaponSwitchTest;
	const FSwitchFixture F;
	F.Put(F.Gun, -3, 0);
	F.Put(F.Gun, 3, 0);
	UWeaponSwitchInputComponent* Input = NewObject<UWeaponSwitchInputComponent>(F.Actor, TEXT("Input"));
	Input->RegisterComponent();
	Input->HandlePick(0);
	TestEqual(TEXT("The first key takes the left weapon"), F.Weapons->GetActiveSlot(), F.Left);
	Input->HandlePick(1);
	TestEqual(TEXT("The second one the middle weapon"), F.Weapons->GetActiveSlot(), F.Centre);
	Input->HandleWheel(FInputActionValue(1.f));
	TestEqual(TEXT("The wheel goes to the right"), F.Weapons->GetActiveSlot(), F.Right);
	Input->HandleWheel(FInputActionValue(-1.f));
	TestEqual(TEXT("... and back"), F.Weapons->GetActiveSlot(), F.Centre);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponSwitchAbilityTest, "TypicalShooter.Weapons.Switch.OnlyTheWeaponInHandAttacks", ItemBuildFixture::Flags)
bool FWeaponSwitchAbilityTest::RunTest(const FString& Parameters)
{
	using namespace WeaponSwitchTest;
	FItem Pistol(TEXT("Weapon"), {});
	Pistol.Build.Ability = UTestItemAttackAbility::StaticClass();
	const FSwitchFixture F(Pistol);
	NewObject<UWeaponAbilityComponent>(F.Actor, TEXT("Attack"))->RegisterComponent();
	const auto Attacking = [&F]() -> UInventoryItem*
	{
		TArray<FGameplayAbilitySpec*> Specs;
		for (FGameplayAbilitySpec& Spec : F.Asc->GetActivatableAbilities())
		{
			if (Spec.InputID == static_cast<int32>(EAttackInputID::PrimaryAttack))
			{
				Specs.Add(&Spec);
			}
		}
		return Specs.Num() == 1 ? Cast<UInventoryItem>(Specs[0]->SourceObject.Get()) : nullptr;
	};
	UInventoryItem* BuiltIn = F.BaseOf(F.Centre);
	TestTrue(TEXT("The built-in weapon attacks"), BuiltIn && Attacking() == BuiltIn);
	UInventoryItem* Rifle = F.Put(Pistol, 3, 0);
	TestTrue(TEXT("A weapon in another slot does not"), Attacking() == BuiltIn);
	F.Weapons->SelectAt(2);
	TestTrue(TEXT("In hand it does, alone"), Attacking() == Rifle);
	F.Inventory->RemoveItem(Rifle);
	TestTrue(TEXT("Taken out, it gives way to the built-in one"), Attacking() == BuiltIn);
	F.Put(F.Gun, 0, 0);
	TestNull(TEXT("A weapon without an ability does nothing"), Attacking());
	return true;
}

#endif
