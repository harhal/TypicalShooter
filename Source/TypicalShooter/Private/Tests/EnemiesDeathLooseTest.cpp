// What a dying demon drops lies on the floor until the fire is through with it, it does not sink with the body.

#if WITH_DEV_AUTOMATION_TESTS

#include "Algo/Find.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"

namespace EnemiesDeathLooseTest
{
	/** A thing a demon loses as it dies; its component and its bone are named alike. */
	struct FDropped
	{
		const TCHAR* Demon;
		const TCHAR* Part;
	};

	const FDropped Things[] = {
		{EnemyTypesTestContent::Buffer, TEXT("Cup")},
		{EnemyTypesTestContent::Buffer, TEXT("Tablet")},
		{EnemyTypesTestContent::Summoner, TEXT("Megaphone")}};

	USkeletalMeshComponent* FindPart(const AEnemyCharacter& Demon, const TCHAR* Name)
	{
		TInlineComponentArray<USkeletalMeshComponent*> Parts(&Demon);
		USkeletalMeshComponent* const* Found = Algo::FindByPredicate(Parts, [Name](const USkeletalMeshComponent* Part) { return Part->GetName() == Name; });
		return Found ? *Found : nullptr;
	}

	/** How far the fire is through with what lies at Height, 0 - untouched, 1 and more - burnt away. */
	float FireAt(const USkeletalMeshComponent& Part, double Height)
	{
		const UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(Part.GetMaterial(0));
		float Burn = 0.f, Floor = 0.f, Reach = 0.f, Upwards = 0.f;
		if (!Material || !Material->GetScalarParameterValue(FName(TEXT("Burn")), Burn) || !Material->GetScalarParameterValue(FName(TEXT("BurnFloor")), Floor)
			|| !Material->GetScalarParameterValue(FName(TEXT("BurnReach")), Reach) || !Material->GetScalarParameterValue(FName(TEXT("BurnUpwards")), Upwards))
		{
			return 1.f;
		}
		const float First = Upwards * FMath::Clamp((Height - Floor) / Reach, 0.0, 1.0);
		return (Burn - First) / (1.f - Upwards);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesDeathLooseTest, "TypicalShooter.Enemies.Death.DroppedThingsLieOnTheFloor", ShootingTest::Flags)
bool FEnemiesDeathLooseTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesDeathLooseTest;
	constexpr float Step = 0.05f;
	for (const FDropped& Thing : Things)
	{
		UClass* Class = EnemyTypesTestContent::LoadTypeClass(Thing.Demon);
		if (!TestNotNull(Thing.Demon, Class))
		{
			continue;
		}
		const ShootingTest::FWorldFixture F(true);
		EnemiesTest::SpawnFloor(F);
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AEnemyCharacter* Demon = F.World->SpawnActor<AEnemyCharacter>(Class, FVector(0.0, 0.0, 100.0), FRotator::ZeroRotator, Params);
		F.Tick(0.5f);
		const USkeletalMeshComponent* Part = FindPart(*Demon, Thing.Part);
		if (!TestNotNull(Thing.Part, Part))
		{
			continue;
		}
		const FName Bone(FString(Thing.Part).ToLower());
		const double Floor = Demon->GetActorLocation().Z - Demon->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		EnemiesTest::Hit(Demon, 100000.f);
		double Lowest = UE_BIG_NUMBER;
		double Landed = UE_BIG_NUMBER;
		float FireAtLanding = 1.f;
		for (float Passed = 0.f; Demon->GetLifeSpan() > 2.f * Step; Passed += Step)
		{
			F.Tick(Step);
			const double Height = Part->GetSocketLocation(Bone).Z;
			Lowest = FMath::Min(Lowest, Height - Floor);
			if (Landed > Passed && Height - Floor < 10.0)
			{
				Landed = Passed;
				FireAtLanding = FireAt(*Part, Height);
			}
		}
		const FString What = FString::Printf(TEXT("%s, %s"), Thing.Demon, Thing.Part);
		TestTrue(FString::Printf(TEXT("%s: it stays above the floor (%.1f cm)"), *What, Lowest), Lowest > 0.0);
		TestTrue(FString::Printf(TEXT("%s: it is still there when it lands (burnt %.2f)"), *What, FireAtLanding), FireAtLanding < 0.3f);
		TestTrue(FString::Printf(TEXT("%s: it is burnt away in the end"), *What), FireAt(*Part, Part->GetSocketLocation(Bone).Z + 20.0) >= 1.f);
	}
	return true;
}

#endif
