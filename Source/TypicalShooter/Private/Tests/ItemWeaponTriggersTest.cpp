// What else a weapon's ability learns about its shots and its slot (ItemUpgrades R42): explosions, kills, the end of the range, the
// time in flight, every few shots, a jam. Bare game world, server side.

#include "Tests/ItemAttackFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Shooting/HealthComponent.h"

namespace ItemWeaponTriggersTest
{
	using namespace ItemAttackTest;

	FItem MakeColdGun()
	{
		FItem Gun = MakeGun();
		Gun.Own(TEXT("HeatPerShot"), 0.f);
		return Gun;
	}

	FItem MakeExplosiveGun()
	{
		FItem Gun = MakeColdGun();
		Gun.Own(TEXT("ExplosionDamage"), 20.f);
		Gun.Own(TEXT("ExplosionRadius"), 300.f);
		return Gun;
	}

	/** From now on the dummy can die: it has this much health. */
	void MakeMortal(ATestDummy& Dummy, const float Health)
	{
		UHealthComponent* Component = NewObject<UHealthComponent>(&Dummy);
		Component->MaxHealth = Health;
		Component->RegisterComponent();
	}

	/** Kinds without "Item.Trigger.", in order. */
	FString Kinds(const TArray<FItemTrigger>& Triggers)
	{
		return FString::JoinBy(Triggers, TEXT(" "), [](const FItemTrigger& Each) { return Each.Kind.ToString().RightChop(13); });
	}

	const FItemTrigger* Find(const TArray<FItemTrigger>& Triggers, const FGameplayTag& Kind)
	{
		return Triggers.FindByPredicate([&Kind](const FItemTrigger& Each) { return Each.Kind == Kind; });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemTriggerExplosionTest, "TypicalShooter.ItemAbilities.Trigger.Explosion", ItemBuildFixture::Flags)
bool FItemTriggerExplosionTest::RunTest(const FString& Parameters)
{
	using namespace ItemWeaponTriggersTest;
	const FAttackFixture F(MakeExplosiveGun());
	F.Pull();
	F.Tick(0.3f);
	TestEqual(TEXT("A hit, then its explosion"), Kinds(F.GetAttack()->Triggers), FString(TEXT("Hit.Target Explosion")));
	if (const FItemTrigger* Explosion = Find(F.GetAttack()->Triggers, ItemTriggerTags::Item_Trigger_Explosion))
	{
		TestTrue(TEXT("... at the dummy"), Explosion->Location.X > 400.f && Explosion->Location.X < 460.f);
		TestTrue(TEXT("... off its surface"), Explosion->Normal.X < -0.9f);
		TestEqual(TEXT("... with its own damage"), Explosion->Amount, 20.f);
		TestTrue(TEXT("... with what was hit"), Explosion->Target == F.Dummy);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemTriggerFuseTest, "TypicalShooter.ItemAbilities.Trigger.ExplosionOfAGrenade", ItemBuildFixture::Flags)
bool FItemTriggerFuseTest::RunTest(const FString& Parameters)
{
	using namespace ItemWeaponTriggersTest;
	FItem Launcher = MakeExplosiveGun();
	Launcher.Own(TEXT("FuseTime"), 0.5f);
	Launcher.Own(TEXT("ProjectileSpeed"), 1500.f);
	FItemProjectile Grenade;
	Grenade.ProjectileClass = ATestGrenade::StaticClass();
	Launcher.Build.Rules.AddDefaulted_GetRef().Contribution.Replacements.Add(TInstancedStruct<FItemBehavior>::Make<FItemProjectile>(Grenade));
	const FAttackFixture F(Launcher);
	F.Pull();
	F.Tick(0.4f);
	TestEqual(TEXT("Nothing before the fuse ends"), Kinds(F.GetAttack()->Triggers), FString());
	F.Tick(0.2f);
	TestEqual(TEXT("The end of the fuse tells"), Kinds(F.GetAttack()->Triggers), FString(TEXT("Explosion")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemTriggerKillTest, "TypicalShooter.ItemAbilities.Trigger.Kill", ItemBuildFixture::Flags)
bool FItemTriggerKillTest::RunTest(const FString& Parameters)
{
	using namespace ItemWeaponTriggersTest;
	const FAttackFixture F(MakeColdGun());
	MakeMortal(*F.Dummy, 15.f);
	const TArray<FItemTrigger>& Triggers = F.GetAttack()->Triggers;
	F.Pull();
	F.Tick(0.3f);
	TestEqual(TEXT("Alive"), Kinds(Triggers), FString(TEXT("Hit.Target")));
	F.Pull();
	F.Tick(0.3f);
	TestEqual(TEXT("The hit that kills tells both"), Kinds(Triggers), FString(TEXT("Hit.Target Hit.Target Kill")));
	if (const FItemTrigger* Kill = Find(Triggers, ItemTriggerTags::Item_Trigger_Kill))
	{
		TestTrue(TEXT("... of the dummy"), Kill->Target == F.Dummy);
		TestTrue(TEXT("... where it is"), Kill->Location.Equals(F.Dummy->GetActorLocation(), 1.0));
		TestTrue(TEXT("... the way of the shot"), Kill->Direction.Equals(FVector::ForwardVector, 0.05f));
		TestEqual(TEXT("... with its damage"), Kill->Amount, 10.f);
	}
	F.Pull();
	F.Tick(0.3f);
	TestEqual(TEXT("Nobody dies twice"), Kinds(Triggers), FString(TEXT("Hit.Target Hit.Target Kill Hit.Target")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemTriggerExplosionKillTest, "TypicalShooter.ItemAbilities.Trigger.KillByTheExplosion", ItemBuildFixture::Flags)
bool FItemTriggerExplosionKillTest::RunTest(const FString& Parameters)
{
	using namespace ItemWeaponTriggersTest;
	const FAttackFixture F(MakeExplosiveGun());
	ATestDummy* Neighbour = F.World->SpawnActor<ATestDummy>(FVector(400.f, 200.f, 0.f), FRotator::ZeroRotator);
	MakeMortal(*Neighbour, 15.f);
	F.Pull();
	F.Tick(0.3f);
	TestEqual(TEXT("The explosion kills beside the hit"), Kinds(F.GetAttack()->Triggers), FString(TEXT("Hit.Target Explosion Kill")));
	if (const FItemTrigger* Kill = Find(F.GetAttack()->Triggers, ItemTriggerTags::Item_Trigger_Kill))
	{
		TestTrue(TEXT("... the neighbour"), Kill->Target == Neighbour);
		TestTrue(TEXT("... away from the centre"), Kill->Direction.Y > 0.9f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemTriggerLimitTest, "TypicalShooter.ItemAbilities.Trigger.Limit", ItemBuildFixture::Flags)
bool FItemTriggerLimitTest::RunTest(const FString& Parameters)
{
	using namespace ItemWeaponTriggersTest;
	FItem Gun = MakeColdGun();
	Gun.Build.Traits.AddTag(Trait(TEXT("Piercing")));
	Gun.Own(TEXT("Range"), 1000.f);
	const FAttackFixture F(Gun);
	F.Pull();
	F.Tick(0.5f);
	TestEqual(TEXT("A shot that went through somebody ends in silence"), Kinds(F.GetAttack()->Triggers), FString(TEXT("Hit.Target")));
	F.GetAttack()->Triggers.Reset();
	F.Dummy->Destroy();
	F.Pull();
	F.Tick(0.5f);
	TestEqual(TEXT("One that hit nobody tells"), Kinds(F.GetAttack()->Triggers), FString(TEXT("Limit")));
	if (const FItemTrigger* Limit = Find(F.GetAttack()->Triggers, ItemTriggerTags::Item_Trigger_Limit))
	{
		TestTrue(FString::Printf(TEXT("... at the end of the range (%.0f)"), Limit->Location.X), Limit->Location.X >= 990.f && Limit->Location.X < 1200.f);
		TestTrue(TEXT("... where it was going"), Limit->Direction.Equals(FVector::ForwardVector, 0.05f));
		TestNull(TEXT("... nobody"), Limit->Target.Get());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemTriggerFlightTest, "TypicalShooter.ItemAbilities.Trigger.Flight", ItemBuildFixture::Flags)
bool FItemTriggerFlightTest::RunTest(const FString& Parameters)
{
	using namespace ItemWeaponTriggersTest;
	FItem Gun = MakeColdGun();
	Gun.Own(TEXT("ProjectileSpeed"), 1000.f);
	const FAttackFixture F(Gun);
	F.GetAttack()->TriggerFlightTime = 0.2f;
	F.Pull();
	F.Tick(0.3f);
	TestEqual(TEXT("Once in flight"), Kinds(F.GetAttack()->Triggers), FString(TEXT("Flight")));
	if (const FItemTrigger* Flight = Find(F.GetAttack()->Triggers, ItemTriggerTags::Item_Trigger_Flight))
	{
		TestTrue(FString::Printf(TEXT("... on the way (%.0f)"), Flight->Location.X), Flight->Location.X > 150.f && Flight->Location.X < 260.f);
		TestEqual(TEXT("... after so many seconds"), Flight->Amount, 0.2f);
	}
	F.Tick(0.5f);
	F.GetAttack()->Triggers.Reset();
	F.GetAttack()->TriggerFlightTime = 2.f;
	F.Pull();
	F.Tick(2.5f);
	TestEqual(TEXT("A shot that has ended before does not"), Kinds(F.GetAttack()->Triggers), FString(TEXT("Hit.Target")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemTriggerShotTest, "TypicalShooter.ItemAbilities.Trigger.EveryFewShots", ItemBuildFixture::Flags)
bool FItemTriggerShotTest::RunTest(const FString& Parameters)
{
	using namespace ItemWeaponTriggersTest;
	const FAttackFixture F(MakeColdGun());
	F.Dummy->Destroy();
	F.GetAttack()->TriggerEveryShots = 3;
	const auto Told = [&F]
	{
		return F.GetAttack()->Triggers.FilterByPredicate([](const FItemTrigger& Each) { return Each.Kind == ItemTriggerTags::Item_Trigger_Shot; });
	};
	for (int32 Shot = 1; Shot <= 6; ++Shot)
	{
		F.Pull();
		TestEqual(FString::Printf(TEXT("After %d shots"), Shot), Told().Num(), Shot / 3);
		F.Tick(0.2f);
	}
	if (const TArray<FItemTrigger> All = Told(); !All.IsEmpty())
	{
		TestTrue(TEXT("From the muzzle"), All[0].Location.Size() < 150.0);
		TestTrue(TEXT("... where it goes"), All[0].Direction.Equals(FVector::ForwardVector, 0.05f));
		TestEqual(TEXT("... with the damage"), All[0].Amount, 10.f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemTriggerJamTest, "TypicalShooter.ItemAbilities.Trigger.Jam", ItemBuildFixture::Flags)
bool FItemTriggerJamTest::RunTest(const FString& Parameters)
{
	using namespace ItemWeaponTriggersTest;
	FItem Gun = MakeGun();
	Gun.Own(TEXT("HeatPerShot"), 100.f);
	Gun.Own(TEXT("Cooling"), 200.f);
	const FAttackFixture F(Gun);
	F.Pull();
	F.Tick(0.3f);
	TestEqual(TEXT("The shot that overheats tells of the jam, then of the hit"), Kinds(F.GetAttack()->Triggers), FString(TEXT("Heat.Jammed Hit.Target")));
	F.Tick(0.5f);
	TestEqual(TEXT("... and once cold"), Kinds(F.GetAttack()->Triggers), FString(TEXT("Heat.Jammed Hit.Target Heat.Cold")));
	return true;
}

#endif
