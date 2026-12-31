// Weapons linked one to another: every one fires the next, and a chain whose weapon was touched is cut (ItemUpgrades R45, R49).
// The weapons get their abilities the way of the game: from the weapon in hand.

#include "Tests/ItemAttackFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Weapons/ActiveWeaponComponent.h"
#include "Weapons/WeaponAbilityComponent.h"

namespace ItemChainTest
{
	using namespace ItemAttackTest;

	/** Takes a weapon on the right, a battery above on the right. */
	FItem MakeLink()
	{
		FItem Link = MakeGun();
		Link.Own(TEXT("HeatPerShot"), 1.f);
		Link.Build.Ports = { Port(EHexFace::Right, TEXT("Weapon")), Port(EHexFace::TopRight, TEXT("Power")) };
		Link.Build.Ability = UTestItemAttackAbility::StaticClass();
		return Link;
	}

	/** First -> Second -> Third in the centre slot, one more gun in the slot on the left. The first two fire the next one to four
	 *  sides of a hit; Side stands where one of the second's shots goes. */
	struct FChainFixture : FAbilityFixture
	{
		UInventoryItem* First = nullptr;
		UInventoryItem* Second = nullptr;
		UInventoryItem* Third = nullptr;
		UActiveWeaponComponent* Weapons = nullptr;
		ATestDummy* Dummy = nullptr;
		ATestDummy* Side = nullptr;

		FChainFixture() : FAbilityFixture(MakeLink())
		{
			World->SetBegunPlay(true);
			UInventorySlotLayout* Layout = DuplicateObject(Inventory->GetSlotLayout(), GetTransientPackage());
			Layout->Slots.SetNum(1);
			Layout->Slots.Add({ FHhAxialCoord(-3, 0), Role(TEXT("Weapon")) });
			Inventory->SetSlots(Layout, { 0, 1 });
			Weapons = NewObject<UActiveWeaponComponent>(Actor, TEXT("Weapons"));
			Weapons->RegisterComponent();
			NewObject<UWeaponAbilityComponent>(Actor, TEXT("Attack"))->RegisterComponent();
			Dummy = World->SpawnActor<ATestDummy>(FVector(500.f, 0.f, 0.f), FRotator::ZeroRotator);
			Side = World->SpawnActor<ATestDummy>(FVector(455.f, 1000.f, 0.f), FRotator::ZeroRotator);
			Put(MakeLink(), -3, 0);
			First = Put(MakeLink(), 0, 0);
			Second = Put(MakeLink(), 1, 0);
			Third = Put(MakeLink(), 2, 0);
			GetAttack(First)->LinkedShotsPerHit = 4;
			GetAttack(Second)->LinkedShotsPerHit = 4;
		}

		~FChainFixture() { World->SetBegunPlay(false); }

		UTestItemAttackAbility* GetAttack(const UInventoryItem* Item) const
		{
			for (const FGameplayAbilitySpec& Spec : Asc->GetActivatableAbilities())
			{
				if (Spec.SourceObject == Item)
				{
					return Cast<UTestItemAttackAbility>(Spec.GetPrimaryInstance());
				}
			}
			return nullptr;
		}

		/** The first weapon shoots and hits: the shots of the second one are on their way. */
		void Shoot() const
		{
			for (const FGameplayAbilitySpec& Spec : Asc->GetActivatableAbilities())
			{
				if (Spec.SourceObject == First)
				{
					const FGameplayAbilitySpecHandle Handle = Spec.Handle;
					Asc->TryActivateAbility(Handle);
					break;
				}
			}
			Tick(0.12f);
		}

		int32 CountShots() const
		{
			int32 Count = 0;
			for (TActorIterator<AShotProjectile> It(World); It; ++It)
			{
				++Count;
			}
			return Count;
		}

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

	/** Shots of the second weapon are in the air, Touch happens, they land. Returns whether the third weapon has fired. */
	bool GoesOnAfter(FAutomationTestBase& Test, const TCHAR* What, TFunctionRef<void(const FChainFixture&)> Touch)
	{
		const FChainFixture F;
		F.Shoot();
		Test.TestEqual(FString::Printf(TEXT("%s: the second weapon has fired to four sides"), What), F.CountShots(), 4);
		Touch(F);
		F.Tick(0.3f);
		Test.TestEqual(FString::Printf(TEXT("%s: its shots land all the same"), What), F.Side->GetTotalDamageTaken(), 10.f);
		const int32 Shots = F.CountShots();
		Test.TestTrue(FString::Printf(TEXT("%s: three fly on, four more if the chain goes on"), What), Shots == 3 || Shots == 7);
		return Shots == 7;
	}

	/** Out of its place and back at once. */
	void TakeOutAndBack(FAutomationTestBase& Test, const FChainFixture& F, UInventoryItem* Item)
	{
		const FHhAxialCoord Place = Item == F.First ? FHhAxialCoord(0, 0) : Item == F.Second ? FHhAxialCoord(1, 0) : FHhAxialCoord(2, 0);
		Test.TestTrue(TEXT("Taken out"), F.Inventory->MoveItem(Item, FHhAxialCoord(0, 2)));
		Test.TestTrue(TEXT("Put back"), F.Inventory->MoveItem(Item, Place));
		// The new abilities would fire on: only the old shots must not.
		for (const UInventoryItem* Each : { F.First, F.Second })
		{
			F.GetAttack(Each)->LinkedShotsPerHit = 4;
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemChainGoesOnTest, "TypicalShooter.ItemAbilities.Chain.EveryWeaponFiresTheNext", ItemBuildFixture::Flags)
bool FItemChainGoesOnTest::RunTest(const FString& Parameters)
{
	using namespace ItemChainTest;
	TestTrue(TEXT("Untouched, the third weapon fires"), GoesOnAfter(*this, TEXT("Untouched"), [](const FChainFixture&) {}));
	TestTrue(TEXT("A battery does not cut the chain"), GoesOnAfter(*this, TEXT("Battery"), [](const FChainFixture& F)
	{
		F.Put(MakeAmplifier(), 1, -1);
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemChainCutTest, "TypicalShooter.ItemAbilities.Chain.TouchedWeaponCutsIt", ItemBuildFixture::Flags)
bool FItemChainCutTest::RunTest(const FString& Parameters)
{
	using namespace ItemChainTest;
	TestFalse(TEXT("The first weapon out and back"), GoesOnAfter(*this, TEXT("First"), [this](const FChainFixture& F) { TakeOutAndBack(*this, F, F.First); }));
	TestFalse(TEXT("The second weapon out and back"), GoesOnAfter(*this, TEXT("Second"), [this](const FChainFixture& F) { TakeOutAndBack(*this, F, F.Second); }));
	TestFalse(TEXT("The second weapon destroyed"), GoesOnAfter(*this, TEXT("Destroyed"), [](const FChainFixture& F) { F.Inventory->DestroyItem(F.Second); }));
	TestFalse(TEXT("The third weapon gone: nothing to fire"), GoesOnAfter(*this, TEXT("Third"), [](const FChainFixture& F) { F.Inventory->DestroyItem(F.Third); }));
	TestFalse(TEXT("Another weapon in hand"), GoesOnAfter(*this, TEXT("Switched"), [this](const FChainFixture& F)
	{
		TestTrue(TEXT("Switched"), F.Weapons->SelectAt(0));
	}));
	TestFalse(TEXT("Another weapon in hand and back"), GoesOnAfter(*this, TEXT("Switched back"), [](const FChainFixture& F)
	{
		F.Weapons->SelectAt(0);
		F.Weapons->SelectAt(1);
		F.GetAttack(F.Second)->LinkedShotsPerHit = 4;
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemChainOldAbilityTest, "TypicalShooter.ItemAbilities.Chain.OldAbilityHearsNothing", ItemBuildFixture::Flags)
bool FItemChainOldAbilityTest::RunTest(const FString& Parameters)
{
	using namespace ItemChainTest;
	const FChainFixture F;
	F.Shoot();
	const TStrongObjectPtr<UTestItemAttackAbility> Old(F.GetAttack(F.Second));
	TakeOutAndBack(*this, F, F.First);
	TestTrue(TEXT("The weapon has a new ability"), F.GetAttack(F.Second) != Old.Get());
	F.Tick(0.3f);
	TestEqual(TEXT("The shots land"), F.Side->GetTotalDamageTaken(), 10.f);
	TestTrue(TEXT("... the old ability does not hear of it"), Old->Triggers.IsEmpty());
	TestTrue(TEXT("... nor the new one"), F.GetAttack(F.Second)->Triggers.IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemChainAbilitiesTest, "TypicalShooter.ItemAbilities.Chain.AbilitiesFollowTheLinks", ItemBuildFixture::Flags)
bool FItemChainAbilitiesTest::RunTest(const FString& Parameters)
{
	using namespace ItemChainTest;
	const FChainFixture F;
	TestEqual(TEXT("One ability a weapon of the chain"), F.Asc->GetActivatableAbilities().Num(), 3);
	F.Weapons->SelectAt(0);
	TestEqual(TEXT("Another weapon in hand has only its own"), F.Asc->GetActivatableAbilities().Num(), 1);
	F.Weapons->SelectAt(1);
	TestEqual(TEXT("Back in hand, the whole chain works"), F.Asc->GetActivatableAbilities().Num(), 3);
	F.Inventory->DestroyItem(F.Second);
	TestEqual(TEXT("The middle gone, the third weapon is not linked either"), F.Asc->GetActivatableAbilities().Num(), 1);
	return true;
}

#endif
