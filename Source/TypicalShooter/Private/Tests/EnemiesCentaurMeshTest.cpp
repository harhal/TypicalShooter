// Tests of the centaur boss's model as authored (BossCentaur R31, R33, R35): the skinned body with its loose armour, colliders on
// the bones, NeoPlasma containers for tanks, the ragdoll of the beaten.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Enemies/EnemyTankComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Enemies/Types/EnemyLookComponent.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesCentaurTestFixture.h"
#include "Tests/EnemyBodyBlueprint.h"
#include "Tests/NeoPlasmaTestFixture.h"

namespace EnemiesCentaurMeshTest
{
	struct FBody
	{
		const ShootingTest::FWorldFixture F{true};
		AEnemyCentaur* Boss = nullptr;

		FBody()
		{
			Boss = CentaurTest::Spawn(F, false);
			F.Tick(0.2f);
		}

		bool IsReady(FAutomationTestBase& Test) const
		{
			return Test.TestTrue(TEXT("The boss with its mesh"), Boss && Boss->GetMesh()->GetSkeletalMeshAsset());
		}

		UEnemyTankComponent* GetTank(const TCHAR* Name) const { return FindObjectFast<UEnemyTankComponent>(Boss, Name); }

		/** Goes a 1 damage shot from the right side at Point into the body? */
		bool IsHitFromTheRight(const FVector& Point) const
		{
			const float Before = Boss->GetHealth()->GetHealth();
			FProjectileShotParams Params = TestShooting::ShotParams();
			Params.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 1.f);
			Params.Speed = 5000.f;
			const FVector Right = Boss->GetActorRightVector();
			AShotProjectile::SpawnShot(F.World, ATestShotProjectile::StaticClass(), FTransform((-Right).Rotation(), Point + Right * 400.0), Params);
			F.Tick(0.3f);
			return Boss->GetHealth()->GetHealth() < Before;
		}
	};

	/** The container's meshes in sight on Tank's bone, those that show cores or the others. */
	int32 CountShown(const UEnemyTankComponent& Tank, const bool bCores)
	{
		const UStaticMesh* CoreMesh = NeoPlasmaTest::LoadCoreClass().GetDefaultObject()->GetBall()->GetStaticMesh();
		int32 Shown = 0;
		for (const UStaticMeshComponent* Part : TInlineComponentArray<UStaticMeshComponent*>(Tank.GetOwner()))
		{
			const bool bOnTank = Part->GetAttachParent() == &Tank || Part->GetAttachSocketName() == Tank.GetAttachSocketName();
			const bool bCore = Part->GetStaticMesh() && Part->GetStaticMesh() == CoreMesh;
			Shown += bOnTank && Part->IsVisible() && bCore == bCores ? 1 : 0;
		}
		return Shown;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurMeshPartsTest, "TypicalShooter.Enemies.Centaur.Mesh.BodyAndLooseArmour", ShootingTest::Flags)
bool FEnemiesCentaurMeshPartsTest::RunTest(const FString& Parameters)
{
	const EnemiesCentaurMeshTest::FBody Body;
	if (!Body.IsReady(*this))
	{
		return false;
	}
	EnemyBodyBlueprint::TestParts(*this, *Body.Boss, 1);
	TestTrue(TEXT("In armour"), CentaurTest::IsInArmour(*Body.Boss));
	TestTrue(TEXT("Nothing is left of the grey box"), Body.Boss->GetLook()->GetPartMeshes().IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurMeshCollidersTest, "TypicalShooter.Enemies.Centaur.Mesh.CollidersOnBones", ShootingTest::Flags)
bool FEnemiesCentaurMeshCollidersTest::RunTest(const FString& Parameters)
{
	const EnemiesCentaurMeshTest::FBody Body;
	if (!Body.IsReady(*this))
	{
		return false;
	}
	EnemyBodyBlueprint::TestColliders(*this, *Body.Boss, {TEXT("Body"), TEXT("Torso"), TEXT("Head"), TEXT("Launcher"), TEXT("UpperArm_R"), TEXT("LowerArm_L"),
		TEXT("FrontUpper_L"), TEXT("FrontHoof_R"), TEXT("HindLower_L"), TEXT("HindHoof_R")}, {TEXT("TankRight"), TEXT("TankLeft")});
	const USkeletalMeshComponent* Mesh = Body.Boss->GetMesh();
	TestTrue(TEXT("A shot at the head goes in"), Body.IsHitFromTheRight(Mesh->GetBoneLocation(TEXT("Head")) + FVector(0.0, 0.0, 30.0)));
	const FVector Knee = Mesh->GetBoneLocation(TEXT("FrontLower_R"));
	TestTrue(TEXT("... at the front leg too"), Body.IsHitFromTheRight(Knee));
	const FVector Hock = Mesh->GetBoneLocation(TEXT("HindCannon_R"));
	TestFalse(TEXT("Between the legs it flies under the belly"), Body.IsHitFromTheRight(FMath::Lerp(Knee, Hock, 0.5)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurMeshTanksTest, "TypicalShooter.Enemies.Centaur.Mesh.TanksAreContainers", ShootingTest::Flags)
bool FEnemiesCentaurMeshTanksTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurMeshTest;
	const FBody Body;
	if (!Body.IsReady(*this))
	{
		return false;
	}
	UEnemyTankComponent* Left = Body.GetTank(TEXT("TankLeft"));
	UEnemyTankComponent* Right = Body.GetTank(TEXT("TankRight"));
	for (const UEnemyTankComponent* Tank : {Left, Right})
	{
		TestTrue(Tank->GetName() + TEXT(" hangs on its bone"), Tank->GetAttachParent() == Body.Boss->GetMesh() && Tank->GetAttachSocketName() == Tank->GetFName());
		TestEqual(Tank->GetName() + TEXT(" shows its two cores"), CountShown(*Tank, true), 2);
		TestTrue(Tank->GetName() + TEXT(" is a container round them"), CountShown(*Tank, false) > 1);
	}
	TestTrue(TEXT("Each on its side"), (Right->GetComponentLocation() - Left->GetComponentLocation() | Body.Boss->GetActorRightVector()) > 60.0);

	FShotDamage Damage;
	Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Left->GetHealthLeft() + 1.f);
	IShotDamageReceiver::FindOnActor(Body.Boss)->ReceiveShotDamage(Damage, FHitResult(Body.Boss, Left, Left->GetComponentLocation(), FVector::UpVector));
	Body.F.Tick(0.1f);
	TestEqual(TEXT("Exploded: no cores"), CountShown(*Left, true), 0);
	TestEqual(TEXT("... only the burnt frame"), CountShown(*Left, false), 1);

	Body.Boss->GetHealth()->Lose(Body.Boss->GetHealth()->GetMaxHealth());
	Body.F.Tick(0.1f);
	TestTrue(TEXT("A core comes out of the beaten"), Right->TakeCore() != nullptr);
	TestEqual(TEXT("One is left to see"), CountShown(*Right, true), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurMeshRagdollTest, "TypicalShooter.Enemies.Centaur.Mesh.FallsDead", ShootingTest::Flags)
bool FEnemiesCentaurMeshRagdollTest::RunTest(const FString& Parameters)
{
	const EnemiesCentaurMeshTest::FBody Body;
	if (!Body.IsReady(*this))
	{
		return false;
	}
	const USkeletalMeshComponent* Mesh = Body.Boss->GetMesh();
	const double Stood = Mesh->GetBoneLocation(TEXT("Body")).Z;
	const auto GetGlow = [Mesh]()
	{
		float Glow = -1.f;
		Mesh->GetMaterial(0)->GetScalarParameterValue(FName(TEXT("EmissiveStrength")), Glow);
		return Glow;
	};
	TestTrue(TEXT("Its lights are on"), GetGlow() > 0.f);
	Body.Boss->GetHealth()->Lose(Body.Boss->GetHealth()->GetMaxHealth());
	Body.F.Tick(4.f);
	TestTrue(TEXT("A ragdoll"), Mesh->IsAnySimulatingPhysics());
	TestEqual(TEXT("Its lights went out"), GetGlow(), 0.f);
	const FVector Lies = Mesh->GetBoneLocation(TEXT("Body"));
	TestTrue(FString::Printf(TEXT("It fell (%.0f, stood %.0f)"), Lies.Z, Stood), Lies.Z < Stood - 30.0);
	for (const TCHAR* Bone : {TEXT("Body"), TEXT("Torso"), TEXT("Head"), TEXT("Bucket"), TEXT("HindHoof_L")})
	{
		const FVector At = Mesh->GetBoneLocation(Bone);
		TestTrue(FString::Printf(TEXT("%s lies on the floor with the rest (%s)"), Bone, *At.ToCompactString()), At.Z > -10.0 && FVector::Dist2D(At, Lies) < 450.0);
	}
	const UEnemyTankComponent* Tank = Body.GetTank(TEXT("TankLeft"));
	TestTrue(TEXT("The tanks lie with it, whole"), !Tank->HasExploded() && FVector::Dist(Tank->GetComponentLocation(), Lies) < 200.0);
	return true;
}

#endif
