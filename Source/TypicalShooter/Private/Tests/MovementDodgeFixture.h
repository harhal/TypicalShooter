// A character that dodges in a bare world, for the tests of the dodge.

#pragma once

#include "Tests/ItemBuildSlotsFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ItemAbilities/SlotAbilityComponent.h"
#include "ItemBuild/SlotHeatComponent.h"
#include "Items/ItemDefinition.h"
#include "Tests/MovementJumpFixture.h"
#include "Tests/TestDodgeAbility.h"

namespace MovementDodgeTest
{
	using ItemBuildFixture::FItem;
	constexpr int32 DodgeInputId = 8;

	inline FItem MakeDodge(const float Distance, const float Cooling)
	{
		FItem Item(TEXT("Dodge"), {});
		Item.Build.Ability = UTestDodgeAbility::StaticClass();
		Item.Own(TEXT("DodgeDistance"), Distance);
		Item.Own(TEXT("MaxHeat"), 100.f);
		Item.Own(TEXT("Cooling"), Cooling);
		Item.Own(TEXT("HeatPerUse"), 100.f);
		return Item;
	}

	/** Standing on the floor, facing +X, with an inventory whose only slot is the dodge one in the centre, a dodge of 400 cm built in. */
	struct FDodger : MovementJumpTest::FJumper
	{
		const ShootingTest::FWorldFixture& World;
		UInventoryComponent* Inventory = nullptr;
		USlotHeatComponent* Heat = nullptr;
		mutable bool bActiveAfterPress = false;

		explicit FDodger(const ShootingTest::FWorldFixture& F, const bool bOpen = true) : FJumper(F), World(F)
		{
			Inventory = MovementJumpTest::AddInventory(*Character, TEXT("Dodge"));
			UItemDefinition* Definition = NewObject<UItemDefinition>();
			Definition->Manifest = ItemBuildFixture::Manifest(MakeDodge(400.f, 50.f));
			UInventorySlotLayout* Layout = DuplicateObject(Inventory->GetSlotLayout(), GetTransientPackage());
			Layout->Slots[0].BuiltInItem = Definition;
			Inventory->SetSlots(Layout, bOpen ? TArray<int32>{ 0 } : TArray<int32>{});
			Heat = NewObject<USlotHeatComponent>(Character);
			Heat->RegisterComponent();
			USlotAbilityComponent* Abilities = NewObject<USlotAbilityComponent>(Character);
			Abilities->RegisterComponent();
			Abilities->AddBasicAbility(ItemBuildFixture::Role(TEXT("Dodge")), nullptr, DodgeInputId);
			F.Tick(1.f);
		}

		UInventoryItem* Put(const FItem& Item) const { return Inventory->AddItem(ItemBuildFixture::Manifest(Item), FHhAxialCoord(0, 0)); }

		UTestDodgeAbility* GetAbility() const
		{
			const FGameplayAbilitySpec* Spec = Asc->FindAbilitySpecFromInputID(DodgeInputId);
			return Spec ? Cast<UTestDodgeAbility>(Spec->GetPrimaryInstance()) : nullptr;
		}

		/** How far the character got in half a second after the button, going in Direction before it. */
		FVector Dodge(const FVector& Direction = FVector::ZeroVector) const
		{
			const FVector Before = Character->GetActorLocation();
			Character->AddMovementInput(Direction);
			Asc->AbilityLocalInputPressed(DodgeInputId);
			const FGameplayAbilitySpec* Spec = Asc->FindAbilitySpecFromInputID(DodgeInputId);
			bActiveAfterPress = Spec && Spec->IsActive();
			Asc->AbilityLocalInputReleased(DodgeInputId);
			World.Tick(0.5f);
			return Character->GetActorLocation() - Before;
		}
	};
}

#endif
