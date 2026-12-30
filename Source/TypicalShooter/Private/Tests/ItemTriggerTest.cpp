// What an item's ability learns about its shots (ItemUpgrades R42, R49). Bare game world, server side.

#include "Tests/ItemAttackFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/BoxComponent.h"

namespace ItemTriggerTest
{
	/** A wall across the X axis at X. */
	void AddWall(UWorld& World, const float X)
	{
		AActor* Wall = World.SpawnActor<AActor>();
		UBoxComponent* Box = NewObject<UBoxComponent>(Wall);
		Box->InitBoxExtent(FVector(10.f, 500.f, 500.f));
		Box->SetCollisionProfileName(TEXT("BlockAll"));
		Wall->SetRootComponent(Box);
		Box->RegisterComponent();
		Wall->SetActorLocation(FVector(X, 0.f, 0.f));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemTriggerHitTest, "TypicalShooter.ItemAbilities.Trigger.Hit", ItemBuildFixture::Flags)
bool FItemTriggerHitTest::RunTest(const FString& Parameters)
{
	using namespace ItemAttackTest;
	FItem Gun = MakeGun();
	Gun.Build.Traits.AddTag(Trait(TEXT("Piercing")));
	const FAttackFixture F(Gun);
	ItemTriggerTest::AddWall(*F.World, 800.f);
	F.Pull();
	TestTrue(TEXT("Nothing while the shot flies"), F.GetAttack()->Triggers.IsEmpty());
	F.Tick(0.5f);

	const TArray<FItemTrigger>& Triggers = F.GetAttack()->Triggers;
	if (!TestEqual(TEXT("Every hit of a piercing shot tells"), Triggers.Num(), 2))
	{
		return false;
	}
	const FItemTrigger& Dummy = Triggers[0];
	TestEqual(TEXT("First the dummy"), Dummy.Kind, ItemTriggerTags::Item_Trigger_Hit_Target.GetTag());
	TestTrue(TEXT("... named"), Dummy.Target == F.Dummy);
	TestTrue(TEXT("... from the side the shot came"), Dummy.Direction.Equals(FVector::ForwardVector, 0.05f) && Dummy.Normal.X < -0.9f);
	TestTrue(TEXT("... in front of it"), Dummy.Location.X > 400.f && Dummy.Location.X < 460.f);
	TestEqual(TEXT("... with the damage"), Dummy.Amount, 10.f);
	const FItemTrigger& Wall = Triggers[1];
	TestEqual(TEXT("Then the wall"), Wall.Kind, ItemTriggerTags::Item_Trigger_Hit_World.GetTag());
	TestNull(TEXT("... is nobody"), Wall.Target.Get());
	TestTrue(TEXT("... in front of it"), Wall.Location.X > 700.f && Wall.Location.X < 790.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemTriggerLeftSlotTest, "TypicalShooter.ItemAbilities.Trigger.NoneAfterTheSlot", ItemBuildFixture::Flags)
bool FItemTriggerLeftSlotTest::RunTest(const FString& Parameters)
{
	using namespace ItemAttackTest;
	const FAttackFixture F(MakeGun());
	const TStrongObjectPtr<UTestItemAttackAbility> Attack(F.GetAttack());
	F.Pull();
	F.Inventory->MoveItem(F.Gun, FHhAxialCoord(-1, 0));
	F.Tick(0.3f);
	TestEqual(TEXT("The shot in flight still hits"), F.Lost(), 10.f);
	TestTrue(TEXT("... and tells nothing: its weapon has left the slot"), Attack->Triggers.IsEmpty());

	F.Inventory->MoveItem(F.Gun, FHhAxialCoord(0, 0));
	F.Pull();
	F.Asc->ClearAbility(F.Attack);
	F.Tick(0.3f);
	TestEqual(TEXT("The ability taken away: the shot hits"), F.Lost(), 20.f);
	TestTrue(TEXT("... and tells nothing"), Attack->Triggers.IsEmpty());
	return true;
}

#endif
