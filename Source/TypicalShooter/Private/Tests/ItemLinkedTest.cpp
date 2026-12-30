// A weapon linked to another weapon is fired by its host's ability, from any point (ItemUpgrades R41, R43, R44, R48, R50).

#include "Tests/ItemAttackFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Shooting/ShootingSettings.h"

namespace ItemLinkedTest
{
	using namespace ItemAttackTest;

	/** The gun of the attack tests that takes a weapon on the right. */
	FItem MakeHost()
	{
		FItem Host = MakeGun();
		Host.Build.Ports = { Port(EHexFace::Right, TEXT("Weapon")) };
		return Host;
	}

	/** Damage 3, 5 heat per shot. */
	FItem MakeLinked()
	{
		FItem Linked(TEXT("Weapon"), { Port(EHexFace::Right, TEXT("Power")) });
		Linked.Own(TEXT("Damage"), 3.f);
		Linked.Own(TEXT("HeatPerShot"), 5.f);
		Linked.Build.Ability = UTestItemAttackAbility::StaticClass();
		return Linked;
	}

	int32 CountShots(const FAttackFixture& F)
	{
		int32 Count = 0;
		for (TActorIterator<AShotProjectile> It(F.World); It; ++It)
		{
			++Count;
		}
		return Count;
	}

	/** Below the dummy and the owner: nothing is hit. */
	const FVector Away(0.f, 0.f, -5000.f);
	const TArray<FVector> TwoSides = { FVector::RightVector, FVector::LeftVector };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemLinkedFireTest, "TypicalShooter.ItemAbilities.Linked.FiresFromThePoint", ItemBuildFixture::Flags)
bool FItemLinkedFireTest::RunTest(const FString& Parameters)
{
	using namespace ItemLinkedTest;
	const FAttackFixture F(MakeHost());
	UInventoryItem* Linked = F.Put(MakeLinked(), 1, 0);
	TestEqual(TEXT("One shot a direction"), F.GetAttack()->FireLinked(Linked, FVector(500.f, 300.f, 0.f), { FVector::LeftVector, FVector::RightVector }, nullptr), 2);
	TestEqual(TEXT("They fly"), CountShots(F), 2);
	TestEqual(TEXT("The command heats nothing"), F.Heat->GetHeat(F.WeaponSlot), 0.f);
	F.Tick(0.3f);
	TestEqual(TEXT("The one towards the dummy hits with the damage of the linked weapon"), F.Lost(), 3.f);
	TestTrue(TEXT("... which tells its own ability, not the host's"), F.GetAttack()->Triggers.IsEmpty());

	F.GetAttack()->FireLinked(Linked, FVector(500.f, 300.f, 0.f), { FVector::LeftVector }, F.Dummy);
	F.Tick(0.3f);
	TestEqual(TEXT("An ignored target is flown through"), F.Lost(), 3.f);

	FItem Amplifier = MakeAmplifier();
	F.Put(Amplifier, 2, 0);
	F.GetAttack()->FireLinked(Linked, FVector(500.f, 300.f, 0.f), { FVector::LeftVector }, nullptr);
	F.Tick(0.3f);
	TestEqual(TEXT("Its own upgrades count"), F.Lost(), 11.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemLinkedOnHitTest, "TypicalShooter.ItemAbilities.Linked.OnHitToTheSides", ItemBuildFixture::Flags)
bool FItemLinkedOnHitTest::RunTest(const FString& Parameters)
{
	using namespace ItemLinkedTest;
	const FAttackFixture F(MakeHost());
	F.Put(MakeLinked(), 1, 0);
	F.GetAttack()->LinkedShotsPerHit = 5;
	F.Pull();
	F.Tick(0.12f);
	TestEqual(TEXT("The host's hit"), F.Lost(), 10.f);
	TestEqual(TEXT("Five shots of the linked weapon from there"), CountShots(F), 5);
	TestEqual(TEXT("The host took their heat, five times"), F.Heat->GetHeat(F.WeaponSlot), 65.f);
	F.Tick(0.3f);
	TestEqual(TEXT("They go to the sides, past the one that was hit"), F.Lost(), 10.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemLinkedRefusalTest, "TypicalShooter.ItemAbilities.Linked.Refusals", ItemBuildFixture::Flags)
bool FItemLinkedRefusalTest::RunTest(const FString& Parameters)
{
	using namespace ItemLinkedTest;
	const FAttackFixture F(MakeHost());
	FItem Hungry = MakeLinked();
	Hungry.Own(TEXT("Power"), 0.f);
	Hungry.Own(TEXT("RequiredPower"), 50.f);
	FItem Battery(TEXT("Power"), {});
	Battery.Give(TEXT("Power"), 50.f);
	UInventoryItem* Linked = F.Put(Hungry, 1, 0);
	const auto Fire = [&F](UInventoryItem* Weapon) { return F.GetAttack()->FireLinked(Weapon, Away, TwoSides, nullptr); };

	TestEqual(TEXT("Without the power it needs it does not fire"), Fire(Linked), 0);
	F.Put(Battery, 2, 0);
	TestEqual(TEXT("With a battery of its own it does"), Fire(Linked), 2);
	TestEqual(TEXT("Nothing is not a weapon"), Fire(nullptr), 0);
	TestEqual(TEXT("The host is not linked to itself"), Fire(F.Gun), 0);
	F.Inventory->MoveItem(Linked, FHhAxialCoord(-1, 0));
	TestEqual(TEXT("Moved away from the port it is not linked"), Fire(Linked), 0);
	F.Inventory->MoveItem(Linked, FHhAxialCoord(1, 0));
	TestEqual(TEXT("... and back it is"), Fire(Linked), 2);
	F.Inventory->MoveItem(F.Gun, FHhAxialCoord(0, 1));
	TestEqual(TEXT("A host out of its slot fires nothing"), Fire(Linked), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemLinkedBudgetTest, "TypicalShooter.ItemAbilities.Linked.ProjectileBudget", ItemBuildFixture::Flags)
bool FItemLinkedBudgetTest::RunTest(const FString& Parameters)
{
	using namespace ItemLinkedTest;
	const FAttackFixture F(MakeHost());
	UInventoryItem* Linked = F.Put(MakeLinked(), 1, 0);
	const int32 Budget = GetDefault<UShootingSettings>()->MaxLivingProjectiles;
	if (!TestTrue(TEXT("There is a budget"), Budget > 0))
	{
		return false;
	}
	TArray<FVector> Directions;
	Directions.Init(FVector::DownVector, Budget + 3);
	F.World->SpawnActor<ATestShotProjectile>(Away, FRotator::ZeroRotator);
	TestEqual(TEXT("No more than the budget; somebody else's shots do not count"), F.GetAttack()->FireLinked(Linked, Away, Directions, nullptr), Budget);
	TestEqual(TEXT("Then none"), F.GetAttack()->FireLinked(Linked, Away, Directions, nullptr), 0);
	const int32 Before = CountShots(F);
	TestTrue(TEXT("The weapon in hand fires all the same"), F.Pull());
	TestEqual(TEXT("... its shot flies"), CountShots(F), Before + 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemLinkedDirectionsTest, "TypicalShooter.ItemAbilities.Linked.DirectionsAround", ItemBuildFixture::Flags)
bool FItemLinkedDirectionsTest::RunTest(const FString& Parameters)
{
	const FVector Axis(-1.f, 0.f, 0.f);
	const TArray<FVector> Directions = UItemAbility::GetDirectionsAround(Axis, 5);
	TestEqual(TEXT("As many as asked"), Directions.Num(), 5);
	FVector Sum = FVector::ZeroVector;
	for (const FVector& Direction : Directions)
	{
		TestTrue(TEXT("Unit, across the axis"), Direction.IsUnit(0.01f) && FMath::IsNearlyZero(Direction | Axis, 0.01));
		Sum += Direction;
	}
	TestTrue(TEXT("Evenly around it"), Sum.IsNearlyZero(0.01));
	TestEqual(TEXT("None for none"), UItemAbility::GetDirectionsAround(Axis, 0).Num(), 0);
	const TArray<FVector> Flat = UItemAbility::GetDirectionsAround(FVector::ZeroVector, 1);
	TestTrue(TEXT("No axis: around the vertical"), Flat.Num() == 1 && FMath::IsNearlyZero(Flat[0].Z));
	return true;
}

#endif
