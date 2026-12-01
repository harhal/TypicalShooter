// Weapon recoil (receiver abilities R12): every shot kicks the aim (pitch up + random yaw, on the owning client) and
// grows the spread (random deviation of the shot direction, on the server) up to a maximum; the spread recovers over
// time; Accuracy weakens the kick and the spread growth.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameFramework/Controller.h"
#include "Shooting/WeaponKickComponent.h"
#include "Shooting/WeaponSpread.h"
#include "Shooting/WeaponStats.h"
#include "Stats/CharacterStatsAttributeSet.h"
#include "Tests/PowerGridTestFixture.h"
#include "TypicalShooterCharacter.h"

namespace ShootingRecoilTest
{
	/** Armed character with a kick component, the stats set and a powered weapon with Base. */
	struct FRecoilShooter : PowerGridTest::FArmed
	{
		FRecoilShooter(const ShootingTest::FWorldFixture& F, const TArray<FAttackStatBonus>& Base) : FArmed(F)
		{
			NewObject<UWeaponKickComponent>(Character)->RegisterComponent();
			Asc->AddSpawnedAttribute(NewObject<UCharacterStatsAttributeSet>(Character));
			Inventory->AddItem(PowerGridTest::Manifest(EPowerItemType::Source), FHhAxialCoord(0, 0));
			Inventory->AddItem(PowerGridTest::Manifest(EPowerItemType::Receiver, Base), ReceiverSlots::GetLocation(EReceiverSlot::Weapon));
		}

		/** Fires once; the direction of the shot's projectile (zero if none). */
		FVector Shoot(const ShootingTest::FWorldFixture& F)
		{
			Projectiles.Reset();
			const FGameplayAbilitySpec* Spec = FindSpec(EAttackInputID::PrimaryAttack);
			if (Spec)
			{
				Asc->TryActivateAbility(Spec->Handle);
			}
			const FVector Direction = Projectiles.Num() > 0 && Projectiles[0].IsValid() ? Projectiles[0]->GetActorForwardVector() : FVector::ZeroVector;
			F.Tick(0.05f);
			return Direction;
		}

		FRotator Aim() const { return Character->GetController()->GetControlRotation(); }
	};

	float AngleDegrees(const FVector& A, const FVector& B)
	{
		return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(A.GetSafeNormal(), B.GetSafeNormal()), -1.f, 1.f)));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShootingRecoilSpreadTest, "TypicalShooter.Shooting.Recoil.Spread", ShootingTest::Flags)
bool FShootingRecoilSpreadTest::RunTest(const FString& Parameters)
{
	FWeaponSpread Spread;
	TestEqual(TEXT("No spread before the first shot"), Spread.Get(0.0, 3.f), 0.f);
	Spread.AddShot(0.0, 3.f, 2.f, 5.f);
	TestEqual(TEXT("A shot grows the spread"), Spread.Get(0.0, 3.f), 2.f);
	Spread.AddShot(0.0, 3.f, 2.f, 5.f);
	Spread.AddShot(0.0, 3.f, 2.f, 5.f);
	TestEqual(TEXT("... up to the maximum"), Spread.Get(0.0, 3.f), 5.f);
	TestEqual(TEXT("It recovers over time"), Spread.Get(1.0, 3.f), 2.f);
	TestEqual(TEXT("... down to zero"), Spread.Get(10.0, 3.f), 0.f);
	Spread.AddShot(1.0, 3.f, 2.f, 5.f);
	TestEqual(TEXT("A later shot grows the recovered spread"), Spread.Get(1.0, 3.f), 4.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShootingRecoilAccuracyTest, "TypicalShooter.Shooting.Recoil.Accuracy", ShootingTest::Flags)
bool FShootingRecoilAccuracyTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F;
	UAbilitySystemComponent* Asc = F.SpawnWithComponent<UAbilitySystemComponent>();
	Asc->InitAbilityActorInfo(Asc->GetOwner(), Asc->GetOwner());
	Asc->AddSpawnedAttribute(NewObject<UCharacterStatsAttributeSet>(Asc->GetOwner()));
	Asc->SetNumericAttributeBase(UCharacterStatsAttributeSet::GetAttribute(ECharacterStat::Accuracy), 100.f);

	FAttackStats Stats;
	Stats.RecoilPitch = 2.f;
	Stats.RecoilYaw = 1.f;
	Stats.SpreadPerShot = 3.f;
	Stats.SpreadMax = 6.f;
	Stats.SpreadRecovery = 4.f;
	WeaponStats::Apply(Stats, *Asc);
	TestEqual(TEXT("Accuracy divides the pitch kick (R12)"), Stats.RecoilPitch, 1.f);
	TestEqual(TEXT("... the yaw kick"), Stats.RecoilYaw, 0.5f);
	TestEqual(TEXT("... and the spread growth"), Stats.SpreadPerShot, 1.5f);
	TestEqual(TEXT("The maximum stays"), Stats.SpreadMax, 6.f);
	TestEqual(TEXT("The recovery stays"), Stats.SpreadRecovery, 4.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShootingRecoilKickTest, "TypicalShooter.Shooting.Recoil.Kick", ShootingTest::Flags)
bool FShootingRecoilKickTest::RunTest(const FString& Parameters)
{
	using namespace ShootingRecoilTest;
	const ShootingTest::FWorldFixture F(true);
	FRecoilShooter A(F, { { EAttackAttribute::RecoilPitch, 2.f }, { EAttackAttribute::RecoilYaw, 1.f } });
	F.Tick(1.f / 60.f);

	const FRotator Before = A.Aim();
	// Read right after the shot: the test pawn's AI controller turns its control rotation back on the next tick.
	const FGameplayAbilitySpec* Spec = A.FindSpec(EAttackInputID::PrimaryAttack);
	TestTrue(TEXT("The weapon fires"), Spec && A.Asc->TryActivateAbility(Spec->Handle));
	const FRotator After = A.Aim();
	TestEqual(TEXT("A shot kicks the aim up by the pitch recoil (R12)"), static_cast<float>(FRotator::NormalizeAxis(After.Pitch - Before.Pitch)), 2.f, 0.01f);
	const float Yaw = static_cast<float>(FRotator::NormalizeAxis(After.Yaw - Before.Yaw));
	TestTrue(FString::Printf(TEXT("... and sideways within the yaw recoil (%.2f)"), Yaw), FMath::Abs(Yaw) <= 1.f + KINDA_SMALL_NUMBER);
	TestNotNull(TEXT("The player character can be kicked"), GetDefault<ATypicalShooterCharacter>()->FindComponentByClass<UWeaponKickComponent>());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShootingRecoilShotSpreadTest, "TypicalShooter.Shooting.Recoil.ShotSpread", ShootingTest::Flags)
bool FShootingRecoilShotSpreadTest::RunTest(const FString& Parameters)
{
	using namespace ShootingRecoilTest;
	const ShootingTest::FWorldFixture F(true);
	FRecoilShooter A(F, { { EAttackAttribute::SpreadPerShot, 3.f }, { EAttackAttribute::SpreadMax, 3.f } });
	F.Tick(1.f / 60.f);

	const FVector First = A.Shoot(F);
	TestFalse(TEXT("The first shot fires"), First.IsZero());
	TestEqual(TEXT("The first shot goes where the aim is"), AngleDegrees(First, A.Aim().Vector()), 0.f, 0.05f);
	bool bDeviated = false;
	for (int32 Shot = 0; Shot < 5; ++Shot)
	{
		const float Angle = AngleDegrees(A.Shoot(F), A.Aim().Vector());
		TestTrue(FString::Printf(TEXT("Later shots deviate at most by the max spread (%.2f)"), Angle), Angle <= 3.f + 0.05f);
		bDeviated |= Angle > 0.05f;
	}
	TestTrue(TEXT("Later shots deviate from the aim"), bDeviated);
	return true;
}

#endif
