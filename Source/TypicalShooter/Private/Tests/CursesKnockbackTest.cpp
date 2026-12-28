// Knockback curse (receiver abilities R20, R21, R23): a cursed weapon's projectile pushes its target away from the
// shooter, a cursed grenade's explosion pushes everyone it hits away from the centre, a cursed shield's block pushes
// pawns around its owner away. Ticking bare world with a floor, no PIE.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Curses/ReceiverCurse.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Grenade/GrenadeTypes.h"
#include "Shield/ShieldComponent.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "Tests/PowerGridTestFixture.h"
#include "Tests/ReceiverTestParams.h"

namespace CursesKnockbackTest
{
	TInstancedStruct<FReceiverCurse> Knockback()
	{
		return TInstancedStruct<FReceiverCurse>::Make<FKnockbackCurse>(ReceiverTestParams::Knockback());
	}

	/** AI character standing at Location with a plain damage receiver. */
	ACharacter* SpawnTarget(const ShootingTest::FWorldFixture& F, const FVector& Location)
	{
		ACharacter* Target = F.World->SpawnActor<ACharacter>(Location, FRotator::ZeroRotator);
		Target->SpawnDefaultController();
		USimpleDamageReceiverComponent* Receiver = NewObject<USimpleDamageReceiverComponent>(Target);
		Receiver->MaxDurability = 1000.f;
		Receiver->RegisterComponent();
		return Target;
	}

	/** Horizontal speed of Character along Direction after the pending launch is applied. */
	float SpeedAlong(const ShootingTest::FWorldFixture& F, const ACharacter* Character, const FVector& Direction)
	{
		F.Tick(1.f / 30.f);
		return FVector::DotProduct(Character->GetCharacterMovement()->Velocity, Direction);
	}

	FShotDamage Physical(const float Amount)
	{
		FShotDamage Damage;
		Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Amount);
		return Damage;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCursesKnockbackTypesTest, "TypicalShooter.Curses.Knockback.AllTypes", ShootingTest::Flags)
bool FCursesKnockbackTypesTest::RunTest(const FString& Parameters)
{
	const FKnockbackCurse Curse;
	for (const EReceiverSlot Type : ReceiverSlots::GetAll())
	{
		TestTrue(TEXT("Knockback fits every receiver type (R21, R23)"), Curse.AllowsType(Type));
		TestFalse(TEXT("... and describes itself for each"), Curse.GetDescription(Type).IsEmpty());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCursesKnockbackWeaponTest, "TypicalShooter.Curses.Knockback.Weapon", ShootingTest::Flags)
bool FCursesKnockbackWeaponTest::RunTest(const FString& Parameters)
{
	using namespace CursesKnockbackTest;
	const ShootingTest::FWorldFixture F(true);
	PowerGridTest::FArmed A(F);
	FInventoryItemManifest Cursed = PowerGridTest::Manifest(EPowerItemType::Receiver,
		{ { EAttackAttribute::DamagePhysical, 1.f }, { EAttackAttribute::ProjectileSpeed, 20000.f } });
	Cursed.Fragments[0].GetMutable<FPowerGrid_ItemFragment>().Receiver.Curse = Knockback();
	A.Inventory->AddItem(PowerGridTest::Manifest(EPowerItemType::Source), FHhAxialCoord(0, 0));
	A.Inventory->AddItem(Cursed, ReceiverSlots::GetLocation(EReceiverSlot::Weapon));
	const FVector Forward = A.Character->GetActorForwardVector();
	ACharacter* Target = SpawnTarget(F, A.Character->GetActorLocation() + Forward * 600.f);
	F.Tick(0.5f);

	const FGameplayAbilitySpec* Spec = A.FindSpec(EAttackInputID::PrimaryAttack);
	TestTrue(TEXT("Fire"), Spec && A.Asc->TryActivateAbility(Spec->Handle));
	F.Tick(0.1f);
	const float Speed = SpeedAlong(F, Target, Forward);
	TestTrue(FString::Printf(TEXT("The hit pushes the target away from the shooter (%.0f cm/s) (R21)"), Speed), Speed > 300.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCursesKnockbackGrenadeTest, "TypicalShooter.Curses.Knockback.Grenade", ShootingTest::Flags)
bool FCursesKnockbackGrenadeTest::RunTest(const FString& Parameters)
{
	using namespace CursesKnockbackTest;
	const ShootingTest::FWorldFixture F(true);
	PowerGridTest::FArmed Floor(F); // only for its floor
	ACharacter* Right = SpawnTarget(F, FVector(300.f, 500.f, 100.f));
	ACharacter* Left = SpawnTarget(F, FVector(-300.f, 500.f, 100.f));
	F.Tick(0.5f);

	FGrenadeSnapshot Grenade;
	Grenade.Damage = Physical(5.f);
	Grenade.Radius = 600.f;
	Grenade.Explosion = FGrenadeParams().Explosion;
	Grenade.Curse = Knockback();
	Grenade.GetExplosion().Explode(*F.World, FVector(0.f, 500.f, 100.f), Grenade.Curse.GetPtr<FReceiverCurse>());

	TestTrue(TEXT("The explosion pushes everyone it hits away from the centre (R21)"),
		SpeedAlong(F, Right, FVector::ForwardVector) > 300.f && SpeedAlong(F, Left, -FVector::ForwardVector) > 300.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCursesKnockbackShieldTest, "TypicalShooter.Curses.Knockback.Shield", ShootingTest::Flags)
bool FCursesKnockbackShieldTest::RunTest(const FString& Parameters)
{
	using namespace CursesKnockbackTest;
	const ShootingTest::FWorldFixture F(true);
	PowerGridTest::FArmed A(F);
	UShieldComponent* Shield = NewObject<UShieldComponent>(A.Character);
	Shield->RegisterComponent();
	const FVector Owner = A.Character->GetActorLocation();
	ACharacter* Near = SpawnTarget(F, Owner + FVector(0.f, 250.f, 0.f));
	ACharacter* Far = SpawnTarget(F, Owner + FVector(0.f, -1000.f, 0.f));
	F.Tick(0.5f);

	FShieldSnapshot Raised;
	Raised.Capacity = 100.f;
	Raised.Duration = 5.f;
	Raised.Behavior = FShieldParams().Behavior;
	Raised.Curse = Knockback();
	Shield->Raise(Raised);
	Shield->Absorb(Physical(10.f));

	TestTrue(TEXT("A blocked hit pushes pawns around the owner away (R21)"), SpeedAlong(F, Near, FVector::RightVector) > 300.f);
	TestTrue(TEXT("... but not those beyond the radius"), FMath::Abs(SpeedAlong(F, Far, FVector::RightVector)) < 1.f);
	TestTrue(TEXT("... and not the owner"), A.Character->GetCharacterMovement()->Velocity.Size2D() < 1.f);
	return true;
}

#endif
