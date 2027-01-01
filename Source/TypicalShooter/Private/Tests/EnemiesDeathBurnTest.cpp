// Demons burn away after their death clip (Docs/Features/DeathEffects.md R4, R5), in the hand-edited blueprints.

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
		F.Tick(0.2f);
		TestEqual(FString::Printf(TEXT("%s: it falls first"), Name), LeastBurnt(*Demon), 0.f);
		TestEqual(FString::Printf(TEXT("%s: no flames on it yet"), Name), CountFlames(*Demon), 0);
		const double Height = Demon->GetMesh()->GetComponentLocation().Z;
		const TWeakObjectPtr<AEnemyCharacter> Body = Demon;
		F.Tick(Demon->GetLifeSpan() - 0.15f);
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
