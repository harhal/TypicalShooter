// The jump slot (ItemUpgrades R24): without an item the character jumps its own way, an item in the slot replaces the number of
// jumps, their speed and the ability.

#include "Tests/ItemBuildSlotsFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Movement/ItemJumpComponent.h"
#include "Tests/MovementJumpFixture.h"
#include "Tests/TestItemAbility.h"

namespace MovementItemJumpTest
{
	using namespace ItemBuildFixture;

	/** Two jumps of 600 cm/s. */
	FItem MakeDoubleJump()
	{
		FItem Item(TEXT("Jump"), { Port(EHexFace::Right, TEXT("Power")) });
		Item.Own(TEXT("Jumps"), 2.f);
		Item.Own(TEXT("JumpSpeed"), 600.f);
		return Item;
	}

	/** Standing on the floor with an inventory whose only slot is the jump one in the centre. */
	struct FItemJumper : MovementJumpTest::FJumper
	{
		UInventoryComponent* Inventory = nullptr;

		explicit FItemJumper(const ShootingTest::FWorldFixture& F) : FJumper(F)
		{
			Asc->ClearAbility(Jump);
			UInventorySlotLayout* Layout = NewObject<UInventorySlotLayout>();
			Layout->Radius = 2;
			Layout->Slots = { { FHhAxialCoord(0, 0), Role(TEXT("Jump")) } };
			Inventory = NewObject<UInventoryComponent>(Character);
			Inventory->RegisterComponent();
			Inventory->SetSlots(Layout, { 0 });
			NewObject<UItemBuildComponent>(Character)->RegisterComponent();
			UItemJumpComponent* ItemJump = NewObject<UItemJumpComponent>(Character);
			ItemJump->RegisterComponent();
			ItemJump->SetBasicAbility(UJumpGameplayAbility::StaticClass(), MovementJumpTest::JumpInputId);
			F.Tick(1.f);
		}

		UInventoryItem* Put(const FItem& Item, const int32 Q = 0) const { return Inventory->AddItem(Manifest(Item), FHhAxialCoord(Q, 0)); }

		/** Taps the button; true if the character started a jump. */
		bool Tap(const ShootingTest::FWorldFixture& F) const
		{
			const float Before = Movement()->Velocity.Z;
			Asc->AbilityLocalInputPressed(MovementJumpTest::JumpInputId);
			F.Tick(0.05f);
			const bool bRises = Movement()->Velocity.Z > Before; // at once: gravity soon takes the gain
			Release();
			F.Tick(0.05f);
			return bRises;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMovementItemJumpTest, "TypicalShooter.Movement.ItemJump.ReplacesTheBasicJump", ItemBuildFixture::Flags)
bool FMovementItemJumpTest::RunTest(const FString& Parameters)
{
	using namespace MovementItemJumpTest;
	const ShootingTest::FWorldFixture F(true);
	const FItemJumper J(F);
	const float OwnSpeed = GetDefault<UCharacterMovementComponent>()->JumpZVelocity;
	TestTrue(TEXT("The basic jump works without an item"), J.Tap(F));
	TestFalse(TEXT("... once"), J.Tap(F));
	F.Tick(2.f);

	UInventoryItem* Item = J.Put(MakeDoubleJump());
	TestEqual(TEXT("The item has its own speed"), J.Movement()->JumpZVelocity, 600.f);
	TestTrue(TEXT("The first jump"), J.Tap(F));
	TestTrue(TEXT("The second one in the air"), J.Tap(F));
	TestFalse(TEXT("No third"), J.Tap(F));
	F.Tick(3.f);
	TestTrue(TEXT("After the landing it jumps again"), J.Tap(F));
	F.Tick(3.f);

	J.Inventory->DestroyItem(Item);
	TestEqual(TEXT("Taken out: the own speed is back"), J.Movement()->JumpZVelocity, OwnSpeed);
	TestTrue(TEXT("... and the basic jump"), J.Tap(F));
	TestFalse(TEXT("... once"), J.Tap(F));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMovementItemJumpUpgradeTest, "TypicalShooter.Movement.ItemJump.UpgradesWork", ItemBuildFixture::Flags)
bool FMovementItemJumpUpgradeTest::RunTest(const FString& Parameters)
{
	using namespace MovementItemJumpTest;
	const ShootingTest::FWorldFixture F(true);
	const FItemJumper J(F);
	FItem Upgrade(TEXT("Power"), {});
	Upgrade.Give(TEXT("JumpSpeed"), 100.f);
	Upgrade.Give(TEXT("Jumps"), 1.f);
	J.Put(Upgrade, 1);
	J.Put(MakeDoubleJump());
	TestEqual(TEXT("An upgrade adds speed"), J.Movement()->JumpZVelocity, 700.f);
	TestEqual(TEXT("... and a jump"), J.Character->JumpMaxCount, 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMovementItemJumpAbilityTest, "TypicalShooter.Movement.ItemJump.AbilityOfTheItem", ItemBuildFixture::Flags)
bool FMovementItemJumpAbilityTest::RunTest(const FString& Parameters)
{
	using namespace MovementItemJumpTest;
	const ShootingTest::FWorldFixture F(true);
	const FItemJumper J(F);
	const auto IsOnlyAbility = [&J](const UClass* Class)
	{
		const TArray<FGameplayAbilitySpec>& Specs = J.Asc->GetActivatableAbilities();
		return Specs.Num() == 1 && Specs[0].Ability->GetClass() == Class && Specs[0].InputID == MovementJumpTest::JumpInputId;
	};
	TestTrue(TEXT("The button has the basic jump"), IsOnlyAbility(UJumpGameplayAbility::StaticClass()));
	FItem Rocket(TEXT("Jump"), {});
	Rocket.Build.Ability = UTestItemAbility::StaticClass();
	UInventoryItem* Item = J.Put(Rocket);
	TestTrue(TEXT("An item's ability takes the button"), IsOnlyAbility(UTestItemAbility::StaticClass()));
	TestEqual(TEXT("The numbers it lacks are the character's own"), J.Movement()->JumpZVelocity, GetDefault<UCharacterMovementComponent>()->JumpZVelocity);
	J.Inventory->DestroyItem(Item);
	TestTrue(TEXT("Taken out: the basic jump again"), IsOnlyAbility(UJumpGameplayAbility::StaticClass()));
	return true;
}

#endif
