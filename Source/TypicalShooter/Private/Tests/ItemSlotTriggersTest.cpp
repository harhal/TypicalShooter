// What the items of the shield, jump, dodge and rebirth slots are told of (ItemUpgrades R52), and a weapon linked to one of them.

#include "Tests/ShieldItemFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameLoop/PlayerLifeComponent.h"
#include "Tests/GameLoopPlayerFixture.h"
#include "Tests/MovementDodgeFixture.h"
#include "Tests/MovementItemJumpFixture.h"
#include "Tests/TestSlotAbilities.h"

namespace ItemSlotTriggersTest
{
	using namespace ItemBuildFixture;

	/** The last parts of the kinds, in order. */
	FString Kinds(const TArray<FItemTrigger>& Triggers)
	{
		return FString::JoinBy(Triggers, TEXT(" "), [](const FItemTrigger& Trigger) { return Trigger.Kind.GetTagLeafName().ToString(); });
	}

	template <class TAbility>
	TAbility* Find(const UAbilitySystemComponent& Asc)
	{
		for (const FGameplayAbilitySpec& Spec : Asc.GetActivatableAbilities())
		{
			if (TAbility* Ability = Cast<TAbility>(Spec.GetPrimaryInstance()))
			{
				return Ability;
			}
		}
		return nullptr;
	}

	/** A shield fixture whose world runs: 100 of heat, cold again in 1 s. */
	struct FShielded : FShieldFixture
	{
		UTestTriggeredShieldAbility* Shield = nullptr;

		FShielded()
		{
			World->SetBegunPlay(true);
			FItem Item = MakeShield();
			Item.Own(TEXT("Cooling"), 100.f);
			Item.Build.Ability = UTestTriggeredShieldAbility::StaticClass();
			PutShield(Item);
			Shield = Find<UTestTriggeredShieldAbility>(*Asc);
		}

		~FShielded() { World->SetBegunPlay(false); }

		void Tick(const float Seconds) const
		{
			constexpr float Step = 1.f / 60.f;
			for (float Elapsed = 0.f; Elapsed < Seconds; Elapsed += Step)
			{
				++GFrameCounter;
				World->Tick(LEVELTICK_All, Step);
			}
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemSlotTriggersShieldTest, "TypicalShooter.ItemAbilities.SlotTriggers.Shield", ItemBuildFixture::Flags)
bool FItemSlotTriggersShieldTest::RunTest(const FString& Parameters)
{
	using namespace ItemSlotTriggersTest;
	const FShielded F;
	AActor* Shooter = F.World->SpawnActor<AActor>();
	USceneComponent* Root = NewObject<USceneComponent>(Shooter);
	Shooter->SetRootComponent(Root);
	Shooter->SetActorLocation(F.Actor->GetActorLocation() + FVector(0.f, 300.f, 0.f));
	FShotDamage Damage;
	Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 40.f);
	Damage.Instigator = Shooter;
	F.Shield->Absorb(Damage);
	if (TestEqual(TEXT("A stopped hit"), Kinds(F.Shield->Triggers), FString(TEXT("Block"))))
	{
		const FItemTrigger& Block = F.Shield->Triggers[0];
		TestEqual(TEXT("... with what it stopped"), Block.Amount, 40.f);
		TestTrue(TEXT("... from whom"), Block.Target == Shooter && Block.Direction.Equals(FVector::RightVector, 0.01));
	}
	F.Tick(0.6f);
	TestEqual(TEXT("Cooling down without a jam tells nothing"), F.Shield->Triggers.Num(), 1);
	F.Hit(150.f);
	TestEqual(TEXT("The hit that overheats it"), Kinds(F.Shield->Triggers), FString(TEXT("Block Jammed Block")));
	F.Hit(50.f);
	F.Tick(0.8f);
	TestEqual(TEXT("Jammed: nothing"), F.Shield->Triggers.Num(), 3);
	F.Tick(0.4f);
	TestEqual(TEXT("Cold again, once"), Kinds(F.Shield->Triggers), FString(TEXT("Block Jammed Block Cold")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemSlotTriggersJumpTest, "TypicalShooter.ItemAbilities.SlotTriggers.Jump", ItemBuildFixture::Flags)
bool FItemSlotTriggersJumpTest::RunTest(const FString& Parameters)
{
	using namespace ItemSlotTriggersTest;
	const ShootingTest::FWorldFixture F(true);
	const MovementItemJumpTest::FItemJumper J(F);
	FItem Item = MovementItemJumpTest::MakeDoubleJump();
	Item.Build.Ability = UTestTriggeredJumpAbility::StaticClass();
	J.Put(Item);
	const UTestTriggeredJumpAbility* Ability = Find<UTestTriggeredJumpAbility>(*J.Asc);
	J.Tap(F);
	TestEqual(TEXT("From the ground"), Kinds(Ability->Triggers), FString(TEXT("Ground")));
	J.Tap(F);
	TestEqual(TEXT("In the air"), Kinds(Ability->Triggers), FString(TEXT("Ground Air")));
	J.Tap(F);
	F.Tick(3.f);
	if (TestEqual(TEXT("The landing"), Kinds(Ability->Triggers), FString(TEXT("Ground Air Landing"))))
	{
		TestTrue(TEXT("... with its speed"), Ability->Triggers[2].Amount > 600.f);
	}
	J.Tap(F);
	TestEqual(TEXT("And again"), Kinds(Ability->Triggers), FString(TEXT("Ground Air Landing Ground")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemSlotTriggersLinkedTest, "TypicalShooter.ItemAbilities.SlotTriggers.JumpFiresALinkedWeapon", ItemBuildFixture::Flags)
bool FItemSlotTriggersLinkedTest::RunTest(const FString& Parameters)
{
	using namespace ItemSlotTriggersTest;
	const ShootingTest::FWorldFixture F(true);
	const MovementItemJumpTest::FItemJumper J(F);
	FItem Item = MovementItemJumpTest::MakeDoubleJump();
	Item.Build.Ports = { Port(EHexFace::Right, TEXT("Weapon")) };
	Item.Build.Ability = UTestTriggeredJumpAbility::StaticClass();
	J.Put(Item);
	FItem Gun(TEXT("Weapon"), {});
	Gun.Own(TEXT("Damage"), 3.f);
	Gun.Build.Ability = UTestItemAttackAbility::StaticClass();
	UInventoryItem* Linked = J.Put(Gun, 1);
	J.Tap(F);
	F.Tick(2.f);
	const UTestTriggeredJumpAbility* Ability = Find<UTestTriggeredJumpAbility>(*J.Asc);
	TestEqual(TEXT("The landing fires it to both sides"), Ability->LinkedShots, 2);
	J.Inventory->DestroyItem(Linked);
	J.Tap(F);
	F.Tick(2.f);
	TestEqual(TEXT("Taken away it does not fire"), Ability->LinkedShots, 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemSlotTriggersDodgeTest, "TypicalShooter.ItemAbilities.SlotTriggers.Dodge", ItemBuildFixture::Flags)
bool FItemSlotTriggersDodgeTest::RunTest(const FString& Parameters)
{
	using namespace ItemSlotTriggersTest;
	const ShootingTest::FWorldFixture F(true);
	const MovementDodgeTest::FDodger D(F);
	D.Dodge(FVector::RightVector);
	const TArray<FItemTrigger>& Triggers = D.GetAbility()->Triggers;
	if (TestEqual(TEXT("The start and the end"), Kinds(Triggers), FString(TEXT("Start End"))))
	{
		TestTrue(TEXT("Where the dash was going"), Triggers[0].Direction.Equals(FVector::RightVector, 0.01) && Triggers[1].Direction.Equals(FVector::RightVector, 0.01));
		TestTrue(TEXT("At its ends"), FMath::IsNearlyEqual(Triggers[1].Location.Y - Triggers[0].Location.Y, 400., 40.));
	}
	D.Dodge(FVector::RightVector);
	TestEqual(TEXT("A jammed slot: nothing"), Triggers.Num(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemSlotTriggersRebirthTest, "TypicalShooter.ItemAbilities.SlotTriggers.Rebirth", ItemBuildFixture::Flags)
bool FItemSlotTriggersRebirthTest::RunTest(const FString& Parameters)
{
	using namespace ItemSlotTriggersTest;
	const ShootingTest::FWorldFixture F(true);
	const GameLoopPlayerFixture::FPlayer P = GameLoopPlayerFixture::Spawn(F);
	AActor* Actor = P.Asc->GetOwner();
	UInventoryComponent* Inventory = MovementJumpTest::AddInventory(*Actor, TEXT("Rebirth"));
	NewObject<USlotHeatComponent>(Actor)->RegisterComponent();
	USlotAbilityComponent* Abilities = NewObject<USlotAbilityComponent>(Actor);
	Abilities->RegisterComponent();
	Abilities->AddBasicAbility(ItemBuildTags::Item_Role_Rebirth, nullptr, INDEX_NONE);
	P.Life->SetMortal(true);
	FItem Item(TEXT("Rebirth"), {});
	Item.Own(TEXT("RebirthHealth"), 40.f);
	Item.Own(TEXT("MaxHeat"), 100.f);
	Item.Own(TEXT("Cooling"), 1.f);
	Item.Build.Ability = UTestTriggeredRebirthAbility::StaticClass();
	Inventory->AddItem(Manifest(Item), FHhAxialCoord(0, 0));
	const UTestTriggeredRebirthAbility* Ability = Find<UTestTriggeredRebirthAbility>(*P.Asc);
	P.Hit(10.f);
	F.Tick(0.1f);
	TestEqual(TEXT("A usual hit tells nothing"), Ability->Triggers.Num(), 0);
	P.Hit(500.f);
	TestEqual(TEXT("Not in the middle of the hit"), Ability->Triggers.Num(), 0);
	F.Tick(0.1f);
	if (TestEqual(TEXT("After it, once"), Kinds(Ability->Triggers), FString(TEXT("Reborn"))))
	{
		TestEqual(TEXT("... with the health"), Ability->Triggers[0].Amount, 20.f);
	}
	return true;
}

#endif
