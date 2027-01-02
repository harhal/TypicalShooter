// The plating of a robot burns off, its spare parts spill out and stay as a pile (Docs/Features/DeathEffects.md R6-R8), in the
// hand-edited blueprints. A robot joins the list when it gets its spare parts.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Animation/DeathRagdollComponent.h"
#include "Enemies/EnemyDeathComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Scrap/ScrapPile.h"
#include "Scrap/ScrapPileSubsystem.h"
#include "Tests/EnemiesDeathPartsLook.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/ScrapTestFixture.h"

namespace EnemiesDeathPartsTest
{
	/** What a robot of its size must show. */
	struct FRobotType
	{
		const TCHAR* Name; // of its type, or the path of a grey one's class
		/** Enough for a heap. */
		int32 Pieces;
		/** A piece lower than this lies, cm over the floor. */
		double Lies;
		/** Its bone Top is still over StillUp while the first pieces drop, cm. */
		const TCHAR* Top;
		double StillUp;
	};
	const FRobotType RobotTypes[] = {{EnemyTypesTestContent::Enforcer, 25, 15.0, TEXT("head"), 45.0}, {EnemyTypesTestContent::ImpDrone, 12, 15.0, TEXT("body"), 15.0},
		{EnemyTypesTestContent::ShooterPath, 25, 15.0, TEXT("head"), 45.0}, {EnemyTypesTestContent::GreyBossPath, 25, 15.0, TEXT("head"), 60.0},
		{EnemyTypesTestContent::Scavenger, 25, 15.0, TEXT("head"), 45.0}, {TEXT("Leech"), 16, 3.0, TEXT("head"), 4.0}, {TEXT("TieParasite"), 10, 3.0, TEXT("module"), 1.0}};

	static UClass* LoadRobot(const TCHAR* Name)
	{
		return *Name == TEXT('/') ? LoadClass<AEnemyCharacter>(nullptr, Name) : EnemyTypesTestContent::LoadTypeClass(Name);
	}

	/** The longest way from one of Points to the nearest of Others, cm. */
	static double FarthestFromAny(const TArray<FVector>& Points, const TArray<FVector>& Others)
	{
		double Farthest = 0.0;
		for (const FVector& Point : Points)
		{
			double Nearest = UE_BIG_NUMBER;
			for (const FVector& Other : Others)
			{
				Nearest = FMath::Min(Nearest, FVector::Dist(Point, Other));
			}
			Farthest = FMath::Max(Farthest, Nearest);
		}
		return Farthest;
	}

	/** Pieces that lie while the rest is still in the body. */
	static int32 CountOnFloor(const AEnemyCharacter& Robot, const double Lies)
	{
		int32 Count = 0;
		for (const FVector& Place : PlacesOfPieces(Robot))
		{
			Count += Place.Z - Robot.GetMesh()->GetComponentLocation().Z < Lies ? 1 : 0;
		}
		return Count;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesDeathPartsTest, "TypicalShooter.Enemies.Death.RobotFallsApart", ShootingTest::Flags)
bool FEnemiesDeathPartsTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesDeathPartsTest;
	for (const FRobotType& Type : RobotTypes)
	{
		const TCHAR* Name = Type.Name;
		UClass* Class = LoadRobot(Name);
		if (!TestNotNull(Name, Class))
		{
			continue;
		}
		const ShootingTest::FWorldFixture F(true);
		EnemiesTest::SpawnFloor(F);
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AEnemyCharacter* Robot = F.World->SpawnActor<AEnemyCharacter>(Class, FVector(0.0, 0.0, 100.0), FRotator::ZeroRotator, Params);
		F.Tick(0.5f);
		TestTrue(FString::Printf(TEXT("%s: alive it is whole"), Name), Robot->GetMesh()->IsVisible() && !ShowsParts(*Robot));
		EnemiesTest::Hit(Robot, 100000.f);
		F.Tick(0.1f);
		TestFalse(FString::Printf(TEXT("%s: no ragdoll"), Name), Robot->GetDeathRagdoll()->IsRagdolling());
		if (!TestTrue(FString::Printf(TEXT("%s: dead, its spare parts are there under the plating"), Name), ShowsParts(*Robot)))
		{
			continue;
		}
		TestTrue(FString::Printf(TEXT("%s: the plating is still on it"), Name), Robot->GetMesh()->IsVisible() && PlatingBurnt(*Robot) < 0.2f);
		const int32 Pieces = ListPieces(*Robot).Num();
		TestTrue(FString::Printf(TEXT("%s: it is %d pieces, enough for a heap"), Name, Pieces), Pieces >= Type.Pieces);
		F.Tick(0.15f);
		TestTrue(FString::Printf(TEXT("%s: it takes fire while it still falls"), Name), PlatingBurnt(*Robot) > 0.f);
		F.Tick(0.35f);
		const double Top = Robot->GetMesh()->GetBoneLocation(Type.Top).Z - Robot->GetMesh()->GetComponentLocation().Z;
		const int32 Dropped = CountOnFloor(*Robot, Type.Lies);
		TestTrue(FString::Printf(TEXT("%s: pieces drop out while it falls, %d of %d lie, it is %.0f cm high"), Name, Dropped, Pieces, Top),
			Dropped >= Pieces / 8 && Dropped < Pieces / 2 && Top > Type.StillUp);
		F.Tick(Robot->GetLifeSpan() - 0.5f);
		TestTrue(FString::Printf(TEXT("%s: the pieces fell, top %.0f cm"), Name, TopOfPieces(*Robot)), ShowsParts(*Robot) && TopOfPieces(*Robot) < 50.0);
		F.Tick(Robot->GetLifeSpan() - 0.1f);
		TestEqual(FString::Printf(TEXT("%s: the plating is gone before the body is"), Name), PlatingBurnt(*Robot), 1.f);
		const TArray<FVector> Fell = PlacesOfPieces(*Robot);
		const float Scrap = Robot->GetDeath()->Scrap;
		const TWeakObjectPtr<AEnemyCharacter> Body = Robot;
		F.Tick(0.3f);
		TestFalse(FString::Printf(TEXT("%s: the body is gone"), Name), Body.IsValid());
		const TArray<AScrapPile*> Piles = F.World->GetSubsystem<UScrapPileSubsystem>()->GetPiles();
		if (TestEqual(FString::Printf(TEXT("%s: its pile lies"), Name), Piles.Num(), 1))
		{
			TestEqual(FString::Printf(TEXT("%s: the pile holds its scrap"), Name), Piles[0]->GetAmount(), Scrap);
			const TArray<FVector> Lie = ScrapTest::SeenPieces(*Piles[0]);
			TestEqual(FString::Printf(TEXT("%s: as many pieces lie as fell"), Name), Lie.Num(), Fell.Num());
			TestTrue(FString::Printf(TEXT("%s: every piece lies where it fell, %.1f cm off"), Name, FarthestFromAny(Fell, Lie)), FarthestFromAny(Fell, Lie) < 1.0);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesDeathPartsInPlaceTest, "TypicalShooter.Enemies.Death.PartsStartFromTheBody", ShootingTest::Flags)
bool FEnemiesDeathPartsInPlaceTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesDeathPartsTest;
	UClass* Class = EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Enforcer);
	if (!TestNotNull(TEXT("Enforcer"), Class))
	{
		return false;
	}
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEnemyCharacter* Robot = F.World->SpawnActor<AEnemyCharacter>(Class, FVector(0.0, 0.0, 400.0), FRotator::ZeroRotator, Params);
	Robot->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	EnemiesTest::Hit(Robot, 100000.f);
	TestFalse(TEXT("Killed in the air it is not down yet"), Robot->GetDeath()->IsDown());
	const TWeakObjectPtr<AEnemyCharacter> Body = Robot;
	for (int32 Step = 0; Step < 60 && Body.IsValid() && !Body->GetDeath()->IsDown(); ++Step)
	{
		F.Tick(0.03f); // steps as long as those of a slow game: it lands in the middle of one
	}
	F.Tick(0.03f);
	const USkeletalMeshComponent* Parts = Body.IsValid() ? FindParts(*Robot) : nullptr;
	if (TestNotNull(TEXT("It falls apart where it landed"), Parts))
	{
		TestEqual(TEXT("The pieces start from the body, not from where it was a step ago"), Parts->GetComponentLocation(), Robot->GetMesh()->GetComponentLocation(), 0.1f);
	}
	return true;
}

#endif
