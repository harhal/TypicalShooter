// The jump slot (ItemUpgrades R24): without an item the character jumps its own way, an item in the slot replaces the number of
// jumps, their speed and the ability.

#include "Tests/ItemBuildSlotsFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/AssetRegistryModule.h"
#include "ItemAbilities/SlotAbilityComponent.h"
#include "ItemBuild/ItemBuildTags.h"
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
		Item.Build.Ability = UJumpGameplayAbility::StaticClass();
		return Item;
	}

	/** Standing on the floor with an inventory whose only slot is the jump one in the centre. */
	struct FItemJumper : MovementJumpTest::FJumper
	{
		UInventoryComponent* Inventory = nullptr;

		explicit FItemJumper(const ShootingTest::FWorldFixture& F) : FJumper(F)
		{
			Asc->ClearAbility(Jump);
			Inventory = MovementJumpTest::AddInventory(*Character, TEXT("Jump"));
			USlotAbilityComponent* Abilities = NewObject<USlotAbilityComponent>(Character);
			Abilities->RegisterComponent();
			Abilities->AddBasicAbility(Role(TEXT("Jump")), UJumpGameplayAbility::StaticClass(), MovementJumpTest::JumpInputId);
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
	const auto GetSource = [&J]
	{
		const UItemAbility* Ability = Cast<UItemAbility>(J.Asc->GetActivatableAbilities()[0].GetPrimaryInstance());
		return Ability ? Ability->GetItem() : nullptr;
	};
	TestTrue(TEXT("The button has the basic jump"), IsOnlyAbility(UJumpGameplayAbility::StaticClass()));
	TestNull(TEXT("... of no item"), GetSource());
	UInventoryItem* Double = J.Put(MakeDoubleJump());
	TestTrue(TEXT("The jump of an item is its own ability"), IsOnlyAbility(UJumpGameplayAbility::StaticClass()) && GetSource() == Double);
	J.Inventory->DestroyItem(Double);
	FItem Rocket(TEXT("Jump"), {});
	Rocket.Build.Ability = UTestItemAbility::StaticClass();
	UInventoryItem* Item = J.Put(Rocket);
	TestTrue(TEXT("An item's ability takes the button"), IsOnlyAbility(UTestItemAbility::StaticClass()));
	TestEqual(TEXT("The numbers it lacks are the character's own"), J.Movement()->JumpZVelocity, GetDefault<UCharacterMovementComponent>()->JumpZVelocity);
	J.Inventory->DestroyItem(Item);
	TestTrue(TEXT("Taken out: the basic jump again"), IsOnlyAbility(UJumpGameplayAbility::StaticClass()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMovementItemJumpContentTest, "TypicalShooter.Movement.ItemJump.EveryItemHasTheAbility", ItemBuildFixture::Flags)
bool FMovementItemJumpContentTest::RunTest(const FString& Parameters)
{
	TArray<FAssetData> Assets;
	IAssetRegistry::GetChecked().GetAssetsByClass(UItemDefinition::StaticClass()->GetClassPathName(), Assets);
	int32 Jumps = 0;
	for (const FAssetData& Asset : Assets)
	{
		const UItemDefinition* Definition = Cast<UItemDefinition>(Asset.GetAsset());
		const FItemBuild_ItemFragment* Build = Definition ? Definition->Manifest.GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
		if (Build && Build->HasRole(ItemBuildTags::Item_Role_Jump))
		{
			++Jumps;
			TestTrue(Definition->GetName() + TEXT(" jumps"), Build->Ability && Build->Ability->IsChildOf<UItemAbility>());
		}
	}
	TestTrue(TEXT("The game has a jump item"), Jumps > 0);
	return true;
}

#endif
