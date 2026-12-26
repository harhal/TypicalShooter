// Tests for the imp drone's flight in the active mode (enemy tactics R15): a smooth weave in height and sideways within
// the height corridor towards the target, a velocity that never jumps, sliding along a wall in its way, and in a world
// the drone taking off, closing in and getting past a wall.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/BoxComponent.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/Types/EnemyImpDrone.h"
#include "Enemies/Types/ImpDroneFlight.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/TestEnemies.h"

namespace EnemiesTypesKamikazeFlightTest
{
	struct FTrack
	{
		float MinZ = TNumericLimits<float>::Max();
		float MaxZ = TNumericLimits<float>::Lowest();
		float MinY = TNumericLimits<float>::Max();
		float MaxY = TNumericLimits<float>::Lowest();
		float MaxVelocityJump = 0.f;
		FVector End = FVector::ZeroVector;
	};

	/** Flies the pure model for Seconds from Start at a target at the origin over a floor at Z = 0. */
	FTrack Fly(const FImpDroneFlightSettings& Settings, const FVector& Start, const float Seconds, const float SettleTime)
	{
		FTrack Track;
		ImpDroneFlight::FInput In;
		In.Position = Start;
		In.Target = FVector::ZeroVector;
		In.Phase = 0.7f;
		constexpr float Dt = 1.f / 60.f;
		for (float Time = 0.f; Time < Seconds; Time += Dt)
		{
			In.Time = Time;
			const FVector Velocity = ImpDroneFlight::Step(In.Velocity, ImpDroneFlight::DesiredVelocity(In, Settings), Settings.Acceleration, Dt);
			Track.MaxVelocityJump = FMath::Max(Track.MaxVelocityJump, (Velocity - In.Velocity).Size());
			In.Velocity = Velocity;
			In.Position += Velocity * Dt;
			if (Time >= SettleTime)
			{
				Track.MinZ = FMath::Min(Track.MinZ, In.Position.Z);
				Track.MaxZ = FMath::Max(Track.MaxZ, In.Position.Z);
				Track.MinY = FMath::Min(Track.MinY, In.Position.Y);
				Track.MaxY = FMath::Max(Track.MaxY, In.Position.Y);
			}
		}
		Track.End = In.Position;
		return Track;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesKamikazeFlightWeaveTest, "TypicalShooter.Enemies.Types.KamikazeFlightWeave", ShootingTest::Flags)
bool FEnemiesTypesKamikazeFlightWeaveTest::RunTest(const FString& Parameters)
{
	const FImpDroneFlightSettings Settings = GetDefault<ATestEnemyImpDrone>()->Flight;
	const EnemiesTypesKamikazeFlightTest::FTrack Track = EnemiesTypesKamikazeFlightTest::Fly(Settings, FVector(3000.f, 0.f, Settings.MinHeight), 12.f, 4.f);
	const float Slack = 40.f;
	TestTrue(TEXT("Stays above the corridor's floor"), Track.MinZ >= Settings.MinHeight - Slack);
	TestTrue(TEXT("Stays below the corridor's ceiling"), Track.MaxZ <= Settings.MaxHeight + Slack);
	TestTrue(TEXT("Keeps changing height"), Track.MaxZ - Track.MinZ >= 0.5f * (Settings.MaxHeight - Settings.MinHeight));
	TestTrue(TEXT("Keeps moving sideways"), Track.MaxY - Track.MinY >= Settings.SideAmplitude);
	TestTrue(TEXT("Smooth: the velocity never jumps"), Track.MaxVelocityJump <= Settings.Acceleration / 60.f + 1.f);
	const float Distance = FVector::Dist2D(Track.End, FVector::ZeroVector);
	TestTrue(TEXT("Closes in to about its hover distance"), Distance <= Settings.HoverDistance + Settings.SideAmplitude + 50.f);
	TestTrue(TEXT("Does not fly into the target"), Distance >= 0.5f * Settings.HoverDistance);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesKamikazeFlightCorridorTest, "TypicalShooter.Enemies.Types.KamikazeFlightCorridor", ShootingTest::Flags)
bool FEnemiesTypesKamikazeFlightCorridorTest::RunTest(const FString& Parameters)
{
	const FImpDroneFlightSettings Settings = GetDefault<ATestEnemyImpDrone>()->Flight;
	ImpDroneFlight::FInput In;
	In.Target = FVector(0.f, 0.f, 90.f);
	In.FloorZ = 200.f; // a raised floor: the corridor follows it
	for (float Time = 0.f; Time < 10.f; Time += 0.1f)
	{
		In.Time = Time;
		const float Z = ImpDroneFlight::DesiredPoint(In, Settings).Z - In.FloorZ;
		if (Z < Settings.MinHeight - 0.1f || Z > Settings.MaxHeight + 0.1f)
		{
			AddError(FString::Printf(TEXT("Desired height %.1f out of the corridor at %.1f s"), Z, Time));
			return false;
		}
	}
	In.Position = FVector(1000.f, 0.f, 0.f); // on the ground: it climbs
	TestTrue(TEXT("Climbs into the corridor"), ImpDroneFlight::DesiredVelocity(In, Settings).Z > 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesKamikazeFlightAvoidTest, "TypicalShooter.Enemies.Types.KamikazeFlightAvoid", ShootingTest::Flags)
bool FEnemiesTypesKamikazeFlightAvoidTest::RunTest(const FString& Parameters)
{
	const FVector WallNormal(-1.f, 0.f, 0.f); // a wall ahead along +X
	const FVector Into(600.f, 0.f, 0.f);
	const FVector Slid = ImpDroneFlight::Avoid(Into, WallNormal, 1.f, GetDefault<ATestEnemyImpDrone>()->Flight);
	TestTrue(TEXT("No longer into the wall"), FVector::DotProduct(Slid, -WallNormal) <= 0.f);
	TestTrue(TEXT("Slides along it, keeping its speed"), FMath::Abs(Slid.Y) > 0.5f * Into.Size());
	TestTrue(TEXT("The side hint picks the way"), ImpDroneFlight::Avoid(Into, WallNormal, -1.f, GetDefault<ATestEnemyImpDrone>()->Flight).Y < 0.f && Slid.Y > 0.f);
	const FVector Glancing(400.f, 400.f, 0.f);
	const FVector Kept = ImpDroneFlight::Avoid(Glancing, WallNormal, -1.f, GetDefault<ATestEnemyImpDrone>()->Flight);
	TestTrue(TEXT("A glancing course keeps its own side"), Kept.Y > 0.f && FVector::DotProduct(Kept, -WallNormal) <= 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesKamikazeFlightWorldTest, "TypicalShooter.Enemies.Types.KamikazeFlightWorld", ShootingTest::Flags)
bool FEnemiesTypesKamikazeFlightWorldTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEnemyImpDrone* Drone = F.World->SpawnActor<ATestEnemyImpDrone>(FVector(0.f, 0.f, 60.f), FRotator::ZeroRotator, Params);
	ACharacter* Target = F.World->SpawnActor<ACharacter>(FVector(2000.f, 0.f, 100.f), FRotator::ZeroRotator, Params);
	// A tall wall half way, in the straight line: it has to go around.
	AActor* Wall = F.World->SpawnActor<AActor>();
	UBoxComponent* Box = NewObject<UBoxComponent>(Wall);
	Box->SetBoxExtent(FVector(20.f, 200.f, 600.f));
	Box->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Wall->SetRootComponent(Box);
	Box->RegisterComponent();
	Box->SetWorldLocation(FVector(1000.f, 0.f, 600.f));
	F.Tick(0.3f);

	EnemiesTest::Hit(Drone, 1.f); // hurt: takes off
	const FImpDroneFlightSettings& Flight = Drone->Flight;
	float MinHeight = TNumericLimits<float>::Max();
	float MaxHeight = 0.f;
	bool bPassed = false;
	for (float Time = 0.f; Time < 10.f && !bPassed; Time += 0.1f)
	{
		Drone->GetAbilities()->Use(EnemyTags::Ability_TakeOff, Target);
		F.Tick(0.1f);
		if (Time > 1.5f)
		{
			const float Height = Drone->GetActorLocation().Z;
			MinHeight = FMath::Min(MinHeight, Height);
			MaxHeight = FMath::Max(MaxHeight, Height);
		}
		bPassed = Drone->GetActorLocation().X > 1100.f;
	}
	TestEqual(TEXT("Active"), Drone->GetMode(), EImpDroneMode::Active);
	TestEqual(TEXT("Flying"), Drone->GetCharacterMovement()->MovementMode.GetValue(), MOVE_Flying);
	TestTrue(TEXT("Got past the wall"), bPassed);
	TestTrue(TEXT("Off the ground in its corridor"), MinHeight >= Flight.MinHeight - 60.f && MaxHeight <= Flight.MaxHeight + 60.f);
	return true;
}

#endif
