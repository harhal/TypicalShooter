// A character that jumps with the item of its jump slot in a bare world.

#pragma once

#include "Tests/ItemBuildSlotsFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ItemAbilities/SlotAbilityComponent.h"
#include "Tests/MovementJumpFixture.h"

namespace MovementItemJumpTest
{
	using ItemBuildFixture::FItem;

	/** Two jumps of 600 cm/s. */
	inline FItem MakeDoubleJump()
	{
		FItem Item(TEXT("Jump"), { ItemBuildFixture::Port(EHexFace::Right, TEXT("Power")) });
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
			Abilities->AddBasicAbility(ItemBuildFixture::Role(TEXT("Jump")), UJumpGameplayAbility::StaticClass(), MovementJumpTest::JumpInputId);
			F.Tick(1.f);
		}

		UInventoryItem* Put(const FItem& Item, const int32 Q = 0) const { return Inventory->AddItem(ItemBuildFixture::Manifest(Item), FHhAxialCoord(Q, 0)); }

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

#endif
