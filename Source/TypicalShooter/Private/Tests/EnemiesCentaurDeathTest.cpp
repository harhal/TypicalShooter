// The end of the centaur boss (Docs/Features/DeathEffects.md R9, R9a; BossCentaur R35): blasts run over its body, the last one
// throws it down, it burns and falls apart into heaps, its NeoPlasma containers lie beside them; in the hand-edited blueprint.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Animation/DeathRagdollComponent.h"
#include "Floor/FloorSearch.h"
#include "Scrap/ScrapPile.h"
#include "Scrap/ScrapPileSubsystem.h"
#include "Tests/EnemiesCentaurDeathFixture.h"
#include "Tests/ScrapTestFixture.h"

namespace EnemiesCentaurDeathTest
{
	struct FBossScene
	{
		const ShootingTest::FWorldFixture F{true};
		AEnemyCentaur* Boss = nullptr;

		FBossScene()
		{
			Boss = CentaurTest::Spawn(F, false);
			F.Tick(0.2f);
		}

		void Beat(const float Time) const
		{
			Boss->GetHealth()->Lose(Boss->GetHealth()->GetMaxHealth());
			for (int32 Step = 0; Step < 30 && !Boss->GetDeath()->IsDown(); ++Step)
			{
				F.Tick(0.01f); // led by nobody it hangs a little over the floor
			}
			F.Tick(Time);
		}

		TArray<AScrapPile*> Piles() const { return F.World->GetSubsystem<UScrapPileSubsystem>()->GetPiles(); }
	};

	/** Full heaps whose middles are this close overlap at their rims, cm. */
	constexpr double Touching = 65.0;
	/** Nothing of a container is nearer to the middle of a heap, cm: half a heap and half a container. */
	constexpr double Apart = 75.0;
	/** ... nor farther from the nearest one: it lies beside them. */
	constexpr double Beside = 320.0;

	double ToNearestPile(const FBossScene& Scene, const FVector& Place)
	{
		double Nearest = UE_BIG_NUMBER;
		for (const AScrapPile* Pile : Scene.Piles())
		{
			Nearest = FMath::Min(Nearest, FVector::Dist2D(Pile->GetActorLocation(), Place));
		}
		return Nearest;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurBlastsTest, "TypicalShooter.Enemies.Centaur.Death.BlastsThrowItDown", ShootingTest::Flags)
bool FEnemiesCentaurBlastsTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurDeathTest;
	const FBossScene Scene;
	if (!TestNotNull(TEXT("The boss"), Scene.Boss))
	{
		return false;
	}
	const USkeletalMeshComponent& Mesh = *Scene.Boss->GetMesh();
	const double Stood = Mesh.GetBoneLocation(TEXT("Body")).Z;
	Scene.Beat(0.05f);
	const TArray<CentaurDeathTest::FBlast> Blasts = CentaurDeathTest::FindBlasts(*Scene.Boss);
	const UAnimMontage* Fall = Mesh.GetAnimInstance()->GetCurrentActiveMontage();
	if (!TestTrue(FString::Printf(TEXT("A chain of blasts (%d) in %s"), Blasts.Num(), *GetNameSafe(Fall)), Blasts.Num() >= 5))
	{
		return false;
	}
	for (int32 Index = 0; Index < Blasts.Num(); ++Index)
	{
		TestTrue(FString::Printf(TEXT("Blast %d is on a part of the body (%s)"), Index, *Blasts[Index].Bone.ToString()), Mesh.DoesSocketExist(Blasts[Index].Bone));
		TestTrue(FString::Printf(TEXT("The last is larger than blast %d"), Index), Index == Blasts.Num() - 1 || Blasts[Index].Size < Blasts.Last().Size);
		if (Index >= 2)
		{
			const float Gap = Blasts[Index].Time - Blasts[Index - 1].Time;
			const float Before = Blasts[Index - 1].Time - Blasts[Index - 2].Time;
			TestTrue(FString::Printf(TEXT("Blast %d comes sooner than the one before (%.2f, %.2f s)"), Index, Gap, Before), Gap <= Before + 0.02f);
		}
	}
	const float Last = Blasts.Last().Time;
	Scene.F.Tick(Last - 0.15f);
	TestTrue(FString::Printf(TEXT("It still stands before the last one (%.0f of %.0f cm)"), Mesh.GetBoneLocation(TEXT("Body")).Z, Stood), Mesh.GetBoneLocation(TEXT("Body")).Z > Stood - 35.0);
	TestEqual(TEXT("... and does not burn yet"), EnemiesDeathPartsTest::PlatingBurnt(*Scene.Boss), 0.f);
	Scene.F.Tick(1.2f);
	TestTrue(FString::Printf(TEXT("The last one throws it down (%.0f cm)"), Mesh.GetBoneLocation(TEXT("Body")).Z), Mesh.GetBoneLocation(TEXT("Body")).Z < Stood - 30.0);
	TestTrue(TEXT("... and sets it on fire"), EnemiesDeathPartsTest::PlatingBurnt(*Scene.Boss) > 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurFallsApartTest, "TypicalShooter.Enemies.Centaur.Death.FallsApart", ShootingTest::Flags)
bool FEnemiesCentaurFallsApartTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurDeathTest;
	const FBossScene Scene;
	if (!TestNotNull(TEXT("The boss"), Scene.Boss))
	{
		return false;
	}
	const USkeletalMeshComponent& Mesh = *Scene.Boss->GetMesh();
	TestFalse(TEXT("Alive it is whole"), EnemiesDeathPartsTest::ShowsParts(*Scene.Boss));
	Scene.Beat(0.2f);
	TestFalse(TEXT("No ragdoll"), Scene.Boss->GetDeathRagdoll()->IsRagdolling() || Mesh.IsAnySimulatingPhysics());
	float Glow = -1.f;
	TestTrue(TEXT("Its lights went out"), Mesh.GetMaterial(0)->GetScalarParameterValue(FName(TEXT("EmissiveStrength")), Glow) && Glow == 0.f);
	TestTrue(TEXT("Its parts are there under the plating"), EnemiesDeathPartsTest::ShowsParts(*Scene.Boss) && Mesh.IsVisible());
	Scene.F.Tick(CentaurDeathTest::TimeToHeaps(*Scene.Boss) - 0.4f);
	TestEqual(TEXT("The plating burnt off"), EnemiesDeathPartsTest::PlatingBurnt(*Scene.Boss), 1.f);
	TestEqual(TEXT("No heap yet"), Scene.Piles().Num(), 0);
	const TArray<FVector> Fell = EnemiesDeathPartsTest::PlacesOfPieces(*Scene.Boss);

	Scene.F.Tick(0.4f);
	const TArray<AScrapPile*> Piles = Scene.Piles();
	TestEqual(TEXT("Several heaps"), Piles.Num(), 1 + Scene.Boss->GetDeath()->HeapsAside.Num());
	TestTrue(TEXT("... of a boss"), Piles.Num() >= 3);
	for (const AScrapPile* Pile : Piles)
	{
		double Next = UE_BIG_NUMBER;
		for (const AScrapPile* Other : Piles)
		{
			Next = Other == Pile ? Next : FMath::Min(Next, FVector::Dist(Pile->GetActorLocation(), Other->GetActorLocation()));
		}
		TestTrue(FString::Printf(TEXT("They touch and read as one wreck (the next one is %.0f cm away)"), Next), Next < Touching);
	}
	TArray<FVector> Lie;
	for (const AScrapPile* Pile : Piles)
	{
		TestEqual(TEXT("A full heap"), Pile->GetAmount(), 1.f, 0.01f);
		Lie.Append(ScrapTest::SeenPieces(*Pile));
	}
	TestEqual(TEXT("As many pieces lie as fell"), Lie.Num(), Fell.Num());
	double Farthest = 0.0;
	for (const FVector& Piece : Fell)
	{
		double Nearest = UE_BIG_NUMBER;
		for (const FVector& Place : Lie)
		{
			Nearest = FMath::Min(Nearest, FVector::Dist(Piece, Place));
		}
		Farthest = FMath::Max(Farthest, Nearest);
	}
	TestTrue(FString::Printf(TEXT("Every piece lies where it fell (%.1f cm off)"), Farthest), Farthest < 1.0);
	TestTrue(TEXT("Nothing of the body is seen any more"), CentaurDeathTest::IsBodyGone(*Scene.Boss));
	Scene.F.Tick(10.f);
	TestEqual(TEXT("No more heaps come"), Scene.Piles().Num(), Piles.Num());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurContainersTest, "TypicalShooter.Enemies.Centaur.Death.ContainersLieBesideTheHeaps", ShootingTest::Flags)
bool FEnemiesCentaurContainersTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurDeathTest;
	const FBossScene Scene;
	if (!TestNotNull(TEXT("The boss"), Scene.Boss))
	{
		return false;
	}
	UEnemyTankComponent* Blown = FindObjectFast<UEnemyTankComponent>(Scene.Boss, TEXT("TankLeft"));
	FShotDamage Damage;
	Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Blown->GetHealthLeft() + 1.f);
	IShotDamageReceiver::FindOnActor(Scene.Boss)->ReceiveShotDamage(Damage, FHitResult(Scene.Boss, Blown, Blown->GetComponentLocation(), FVector::UpVector));
	Scene.F.Tick(0.1f);
	const FVector Stood = Scene.Boss->GetActorLocation();
	Scene.Beat(CentaurDeathTest::TimeToHeaps(*Scene.Boss) + 1.f);
	for (const UEnemyTankComponent* Tank : CentaurDeathTest::Tanks(*Scene.Boss))
	{
		const FString Name = Tank->GetName();
		const FVector Place = Tank->GetComponentLocation();
		const double ToPile = ToNearestPile(Scene, Place);
		TestTrue(FString::Printf(TEXT("%s is on the floor (%.0f cm)"), *Name, Place.Z), Place.Z > 10.0 && Place.Z < 45.0);
		TestTrue(FString::Printf(TEXT("%s is beside a heap, not under it (%.0f cm)"), *Name, ToPile), ToPile > Apart && ToPile < Beside);
		TestTrue(FString::Printf(TEXT("%s lies where its blueprint says (%s)"), *Name, *(Place - Stood).ToCompactString()), FVector2D(Place - Stood).Equals(Tank->LiesAt, 10.0));
		const int32 Seen = CentaurDeathTest::CountSeen(*Tank);
		TestTrue(FString::Printf(TEXT("%s: %d meshes are seen, a whole one with its cores, a blown one as its frame"), *Name, Seen), Tank->HasExploded() ? Seen == 1 : Seen >= 4);
	}
	TestTrue(TEXT("The blown one stays blown, the other one whole"), Blown->HasExploded() && CentaurDeathTest::Tanks(*Scene.Boss).Num() == 2);

	for (AScrapPile* Pile : Scene.Piles())
	{
		Pile->Destroy();
	}
	Scene.F.Tick(1.f);
	for (const UEnemyTankComponent* Tank : CentaurDeathTest::Tanks(*Scene.Boss))
	{
		TestTrue(FString::Printf(TEXT("%s stays when the heaps are taken"), *Tank->GetName()), CentaurDeathTest::CountSeen(*Tank) > 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurContainersWallTest, "TypicalShooter.Enemies.Centaur.Death.ContainersStayBeforeWalls", ShootingTest::Flags)
bool FEnemiesCentaurContainersWallTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurDeathTest;
	for (const double Yaw : {0.0, 90.0, 180.0, 270.0})
	{
		const FBossScene Scene;
		if (!TestNotNull(TEXT("The boss"), Scene.Boss))
		{
			return false;
		}
		const FVector Way = FRotator(0.0, Yaw, 0.0).Vector();
		constexpr double Distance = 150.0; // just room for its capsule
		AActor* Wall = EnemiesTest::SpawnFloor(Scene.F, FVector(10.0, 1000.0, 300.0));
		Wall->SetActorLocationAndRotation(Way * (Distance + 10.0) + FVector(0.0, 0.0, 300.0), Way.Rotation());
		Scene.Beat(CentaurDeathTest::TimeToHeaps(*Scene.Boss));
		for (const UEnemyTankComponent* Tank : CentaurDeathTest::Tanks(*Scene.Boss))
		{
			const double ToWall = Distance - (Tank->GetComponentLocation() | Way);
			TestTrue(FString::Printf(TEXT("Wall at %.0f deg: %s can be reached (%.0f cm before it)"), Yaw, *Tank->GetName(), ToWall), ToWall > 30.0);
		}
		for (const AScrapPile* Pile : Scene.Piles())
		{
			const double ToWall = Distance - (Pile->GetActorLocation() | Way);
			TestTrue(FString::Printf(TEXT("Wall at %.0f deg: a heap lies before it (%.0f cm)"), Yaw, ToWall), ToWall > 20.0);
		}
	}
	return true;
}

#endif
