// The dodge (ItemUpgrades R24): a dash where the character is going; its slot heats on use and cools to readiness.

#include "Tests/ItemBuildSlotsFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/AssetRegistryModule.h"
#include "ItemAbilities/SlotAbilityComponent.h"
#include "ItemBuild/ItemBuildTags.h"
#include "ItemBuild/SlotHeatComponent.h"
#include "ItemAbilities/ItemAbility.h"
#include "Items/ItemDefinition.h"
#include "Tests/MovementJumpFixture.h"
#include "Tests/TestDodgeAbility.h"

namespace MovementDodgeTest
{
	using namespace ItemBuildFixture;
	constexpr int32 DodgeInputId = 8;
	FItem MakeBaseDodge();

	bool HasAbilityForInput(const UAbilitySystemComponent& Asc, const int32 InputId)
	{
		for (const FGameplayAbilitySpec& Spec : Asc.GetActivatableAbilities())
		{
			if (Spec.InputID == InputId)
			{
				return true;
			}
		}
		return false;
	}

	/** Standing on the floor, facing +X, with an inventory whose only slot is the dodge one in the centre. */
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
			Definition->Manifest = Manifest(MakeBaseDodge());
			UInventorySlotLayout* Layout = DuplicateObject(Inventory->GetSlotLayout(), GetTransientPackage());
			Layout->Slots[0].BuiltInItem = Definition;
			Inventory->SetSlots(Layout, bOpen ? TArray<int32>{ 0 } : TArray<int32>{});
			Heat = NewObject<USlotHeatComponent>(Character);
			Heat->RegisterComponent();
			USlotAbilityComponent* Abilities = NewObject<USlotAbilityComponent>(Character);
			Abilities->RegisterComponent();
			Abilities->AddBasicAbility(Role(TEXT("Dodge")), nullptr, DodgeInputId);
			F.Tick(1.f);
		}

		/** How far the character got in half a second after the button, going in Direction before it. */
		FVector Dodge(const FVector& Direction = FVector::ZeroVector) const
		{
			const FVector Before = Character->GetActorLocation();
			Character->AddMovementInput(Direction);
			Asc->AbilityLocalInputPressed(DodgeInputId);
			for (const FGameplayAbilitySpec& Spec : Asc->GetActivatableAbilities())
			{
				if (Spec.InputID == DodgeInputId)
				{
					bActiveAfterPress = Spec.IsActive();
				}
			}
			Asc->AbilityLocalInputReleased(DodgeInputId);
			World.Tick(0.5f);
			return Character->GetActorLocation() - Before;
		}
	};

	/** 800 cm; its heat takes 1 s to cool. */
	FItem MakeLongDash()
	{
		FItem Item(TEXT("Dodge"), {});
		Item.Build.Ability = UTestDodgeAbility::StaticClass();
		Item.Own(TEXT("DodgeDistance"), 800.f);
		Item.Own(TEXT("MaxHeat"), 100.f);
		Item.Own(TEXT("Cooling"), 100.f);
		Item.Own(TEXT("HeatPerUse"), 100.f);
		return Item;
	}

	FItem MakeBaseDodge()
	{
		FItem Item(TEXT("Dodge"), {});
		Item.Build.Ability = UTestDodgeAbility::StaticClass();
		Item.Own(TEXT("DodgeDistance"), 400.f);
		Item.Own(TEXT("MaxHeat"), 100.f);
		Item.Own(TEXT("Cooling"), 50.f);
		Item.Own(TEXT("HeatPerUse"), 100.f);
		return Item;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMovementDodgeTest, "TypicalShooter.Movement.Dodge.DashesWhereItGoes", ItemBuildFixture::Flags)
bool FMovementDodgeTest::RunTest(const FString& Parameters)
{
	using namespace MovementDodgeTest;
	const ShootingTest::FWorldFixture F(true);
	const FDodger D(F);
	const FVector Left = D.Dodge(FVector(0.f, -1.f, 0.f));
	TestTrue(TEXT("The dodge ability activates"), D.bActiveAfterPress);
	TestTrue(FString::Printf(TEXT("Dodges to the left where it was going (%s)"), *Left.ToCompactString()),
		FMath::IsNearlyEqual(Left.Y, -400., 60.) && FMath::Abs(Left.X) < 10.);
	TestTrue(TEXT("Stops after it"), D.Movement()->Velocity.Size2D() < 10.f);
	TestTrue(TEXT("The slot is hot after using the dodge"), D.Heat->IsJammed(0));
	D.Dodge(FVector(0.f, -1.f, 0.f));
	TestFalse(TEXT("Not again at once"), D.bActiveAfterPress);
	F.Tick(1.5f);
	TestFalse(TEXT("The slot is ready when it cools"), D.Heat->IsJammed(0));
	const FVector Forward = D.Dodge();
	TestTrue(TEXT("After the cooldown it activates again"), D.bActiveAfterPress);
	TestTrue(FString::Printf(TEXT("Standing still, the dodge goes straight ahead (%s)"), *Forward.ToCompactString()),
		FMath::IsNearlyEqual(Forward.X, 400., 60.) && FMath::Abs(Forward.Y) < 10.);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMovementDodgeAirTest, "TypicalShooter.Movement.Dodge.FallsInTheAir", ItemBuildFixture::Flags)
bool FMovementDodgeAirTest::RunTest(const FString& Parameters)
{
	using namespace MovementDodgeTest;
	const ShootingTest::FWorldFixture F(true);
	const FDodger D(F);
	D.Character->SetActorLocation(FVector(0.f, 0.f, 1500.f));
	F.Tick(0.1f);
	const FVector Moved = D.Dodge(FVector(1.f, 0.f, 0.f));
	TestTrue(FString::Printf(TEXT("Dodges in the air and keeps falling (%s)"), *Moved.ToCompactString()), Moved.X > 340. && Moved.Z < -50.);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMovementDodgeUnlockTest, "TypicalShooter.Movement.Dodge.OpensWithItsArea", ItemBuildFixture::Flags)
bool FMovementDodgeUnlockTest::RunTest(const FString& Parameters)
{
	using namespace MovementDodgeTest;
	const ShootingTest::FWorldFixture F(true);
	const FDodger D(F, false);
	TestFalse(TEXT("The basic dodge is unavailable while its area is locked"), HasAbilityForInput(*D.Asc, DodgeInputId));
	TestTrue(TEXT("The area opens"), D.Inventory->OpenArea(0));
	TestTrue(TEXT("Opening the area gives the basic dodge"), HasAbilityForInput(*D.Asc, DodgeInputId));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMovementDodgeItemTest, "TypicalShooter.Movement.Dodge.ItemReplacesTheNumbers", ItemBuildFixture::Flags)
bool FMovementDodgeItemTest::RunTest(const FString& Parameters)
{
	using namespace MovementDodgeTest;
	const ShootingTest::FWorldFixture F(true);
	const FDodger D(F);
	UInventoryItem* Item = D.Inventory->AddItem(Manifest(MakeLongDash()), FHhAxialCoord(0, 0));
	const FGameplayAbilitySpec* Spec = D.Asc->FindAbilitySpecFromInputID(DodgeInputId);
	const UItemAbility* Ability = Spec ? Cast<UItemAbility>(Spec->GetPrimaryInstance()) : nullptr;
	TestTrue(TEXT("The dodge is the ability of the item"), Ability && Ability->GetItem() == Item);
	const double Long = D.Dodge().Size2D();
	TestTrue(FString::Printf(TEXT("The item dodges farther (%.0f)"), Long), FMath::IsNearlyEqual(Long, 800., 80.));
	F.Tick(0.7f);
	TestTrue(TEXT("... and more often"), D.Dodge().Size2D() > 700.);
	F.Tick(1.f);
	D.Inventory->DestroyItem(Item);
	D.Character->SetActorLocation(FVector(0.f, 0.f, D.Character->GetActorLocation().Z)); // away from the edge of the floor
	const double Basic = D.Dodge().Size2D();
	TestTrue(FString::Printf(TEXT("Taken out: the basic dodge (%.0f)"), Basic), FMath::IsNearlyEqual(Basic, 400., 60.));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMovementDodgeContentTest, "TypicalShooter.Movement.Dodge.EveryItemHasItsNumbers", ItemBuildFixture::Flags)
bool FMovementDodgeContentTest::RunTest(const FString& Parameters)
{
	TArray<FAssetData> Assets;
	IAssetRegistry::GetChecked().GetAssetsByClass(UItemDefinition::StaticClass()->GetClassPathName(), Assets);
	int32 Dodges = 0;
	for (const FAssetData& Asset : Assets)
	{
		const UItemDefinition* Definition = Cast<UItemDefinition>(Asset.GetAsset());
		const FItemBuild_ItemFragment* Build = Definition ? Definition->Manifest.GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
		if (!Build || !Build->HasRole(ItemBuildTags::Item_Role_Dodge))
		{
			continue;
		}
		++Dodges;
		TestTrue(Definition->GetName() + TEXT(" dodges"), Build->Ability && Build->Ability->IsChildOf<UItemAbility>());
		for (const FGameplayTag& Property : { ItemBuildTags::Item_Property_DodgeDistance.GetTag(), ItemBuildTags::Item_Property_MaxHeat.GetTag(),
			ItemBuildTags::Item_Property_Cooling.GetTag(), ItemBuildTags::Item_Property_HeatPerUse.GetTag() })
		{
			const FItemOwnProperty* Own = Build->FindProperty(Property);
			TestTrue(Definition->GetName() + TEXT(" has ") + Property.ToString(), Own && Own->Value > 0.f);
		}
	}
	TestTrue(TEXT("The game has a dodge item"), Dodges > 0);
	return true;
}

#endif
