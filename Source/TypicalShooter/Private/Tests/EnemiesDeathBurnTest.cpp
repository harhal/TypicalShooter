// Demons burn away while they fall (Docs/Features/DeathEffects.md R4, R5), in the hand-edited blueprints.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Enemies/EnemyDeathComponent.h"
#include "Materials/MaterialInterface.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"

namespace EnemiesDeathBurnTest
{
	/** How much of the least burnt part that is still seen is burnt away, 0-1; 1: nothing is seen any more. */
	float LeastBurnt(const AEnemyCharacter& Enemy)
	{
		float Least = 1.f;
		for (const UMeshComponent* Part : TInlineComponentArray<UMeshComponent*>(&Enemy))
		{
			if (!Part->IsVisible() || Part->bHiddenInGame)
			{
				continue;
			}
			for (const UMaterialInterface* Material : Part->GetMaterials())
			{
				float Burnt = 0.f;
				if (Material)
				{
					Material->GetScalarParameterValue(FName(TEXT("Burn")), Burnt);
					Least = FMath::Min(Least, Burnt);
				}
			}
		}
		return Least;
	}

	/** Tongues of flame that stand on the body. */
	int32 CountFlames(const AEnemyCharacter& Enemy)
	{
		int32 Flames = 0;
		for (const UInstancedStaticMeshComponent* Part : TInlineComponentArray<UInstancedStaticMeshComponent*>(&Enemy))
		{
			Flames += Part->IsVisible() && Part->GetStaticMesh() ? Part->GetInstanceCount() : 0;
		}
		return Flames;
	}

	/** The longest way from a tongue of flame to the nearest bone of the body, cm. */
	double FarthestFlame(const AEnemyCharacter& Enemy)
	{
		const USkeletalMeshComponent& Body = *Enemy.GetMesh();
		double Farthest = 0.0;
		for (const UInstancedStaticMeshComponent* Part : TInlineComponentArray<UInstancedStaticMeshComponent*>(&Enemy))
		{
			for (int32 Index = 0; Index < Part->GetInstanceCount(); ++Index)
			{
				FTransform Flame;
				Part->GetInstanceTransform(Index, Flame, true);
				double Nearest = UE_BIG_NUMBER;
				for (int32 Bone = 0; Bone < Body.GetNumBones(); ++Bone)
				{
					Nearest = FMath::Min(Nearest, FVector::Dist(Flame.GetLocation(), Body.GetBoneLocation(Body.GetBoneName(Bone))));
				}
				Farthest = FMath::Max(Farthest, Nearest);
			}
		}
		return Farthest;
	}

	AEnemyCharacter* Spawn(const ShootingTest::FWorldFixture& F, UClass* Class)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		return F.World->SpawnActor<AEnemyCharacter>(Class, FVector(0.0, 0.0, 100.0), FRotator::ZeroRotator, Params);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesDeathBurnTest, "TypicalShooter.Enemies.Death.DemonBurnsAway", ShootingTest::Flags)
bool FEnemiesDeathBurnTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesDeathBurnTest;
	for (const TCHAR* Name : {EnemyTypesTestContent::Buffer, EnemyTypesTestContent::Summoner, EnemyTypesTestContent::Caster})
	{
		UClass* Class = EnemyTypesTestContent::LoadTypeClass(Name);
		if (!TestNotNull(Name, Class))
		{
			continue;
		}
		const ShootingTest::FWorldFixture F(true);
		EnemiesTest::SpawnFloor(F);
		AEnemyCharacter* Demon = Spawn(F, Class);
		F.Tick(0.5f);
		TestEqual(FString::Printf(TEXT("%s: alive nothing of it burns"), Name), LeastBurnt(*Demon), 0.f);
		EnemiesTest::Hit(Demon, 100000.f);
		const float Lives = Demon->GetLifeSpan();
		const double Height = Demon->GetMesh()->GetComponentLocation().Z;
		const double Stood = Demon->GetMesh()->GetBoneLocation(TEXT("head")).Z;
		F.Tick(0.4f);
		TestTrue(FString::Printf(TEXT("%s: it burns as soon as it falls"), Name), LeastBurnt(*Demon) > 0.f && CountFlames(*Demon) > 0);
		TestTrue(FString::Printf(TEXT("%s: ... and still stands"), Name), Demon->GetMesh()->GetBoneLocation(TEXT("head")).Z > 0.7 * Stood);
		F.Tick(0.8f);
		TestTrue(FString::Printf(TEXT("%s: the flames fall with the body, one is %.0f cm away from it"), Name, FarthestFlame(*Demon)), FarthestFlame(*Demon) < 20.0);
		TestTrue(FString::Printf(TEXT("%s: it reaches the floor before the fire is through with it (%.2f)"), Name, LeastBurnt(*Demon)),
			Demon->GetMesh()->GetBoneLocation(TEXT("head")).Z < 0.5 * Stood && LeastBurnt(*Demon) < 0.65f);
		const TWeakObjectPtr<AEnemyCharacter> Body = Demon;
		F.Tick(Lives - 1.2f - 0.1f);
		if (TestTrue(FString::Printf(TEXT("%s: the body is still there"), Name), Body.IsValid()))
		{
			TestTrue(FString::Printf(TEXT("%s: flames stand on it"), Name), CountFlames(*Demon) > 0);
			TestTrue(FString::Printf(TEXT("%s: it settles into the fire"), Name), Demon->GetMesh()->GetComponentLocation().Z < Height - 1.0);
			TestEqual(FString::Printf(TEXT("%s: every part is burnt away before the body goes"), Name), LeastBurnt(*Demon), 1.f);
		}
	}
	return true;
}

#endif
