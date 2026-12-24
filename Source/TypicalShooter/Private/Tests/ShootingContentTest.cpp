// The weapon blueprints (NoConstantsInCode): complete by data validation, and a shot or grenade passes through what it has to.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/AssetRegistryModule.h"
#include "Components/SphereComponent.h"
#include "Engine/Blueprint.h"
#include "Misc/DataValidation.h"
#include "Tests/ShootingTestFixture.h"
#include "Tests/TestShooting.h"

namespace ShootingContentTest
{
	/** Class defaults of every blueprint derived from T. */
	template <typename T>
	TArray<const T*> FindDefaults()
	{
		FARFilter Filter;
		Filter.PackagePaths.Add(TEXT("/Game"));
		Filter.ClassPaths.Add(UBlueprint::StaticClass()->GetClassPathName());
		Filter.bRecursivePaths = true;
		Filter.bRecursiveClasses = true;
		Filter.TagsAndValues.Add(FBlueprintTags::NativeParentClassPath, FObjectPropertyBase::GetExportPath(T::StaticClass()));
		TArray<FAssetData> Assets;
		IAssetRegistry::GetChecked().GetAssets(Filter, Assets);
		TArray<const T*> Result;
		for (const FAssetData& Asset : Assets)
		{
			const UBlueprint* Blueprint = Cast<UBlueprint>(Asset.GetAsset());
			if (Blueprint && Blueprint->GeneratedClass)
			{
				Result.Add(Blueprint->GeneratedClass->GetDefaultObject<T>());
			}
		}
		return Result;
	}

	template <typename T>
	TArray<const T*> CheckValid(FAutomationTestBase& Test)
	{
		const TArray<const T*> Defaults = FindDefaults<T>();
		Test.TestFalse(T::StaticClass()->GetName() + TEXT(" has blueprints"), Defaults.IsEmpty());
		for (const T* Default : Defaults)
		{
			FDataValidationContext Context;
			Default->IsDataValid(Context);
			Test.TestEqual(Default->GetClass()->GetName() + TEXT(" is complete"), static_cast<int32>(Context.GetNumErrors()), 0);
		}
		return Defaults;
	}

	template <typename T>
	void CheckProjectiles(FAutomationTestBase& Test)
	{
		for (const T* Projectile : CheckValid<T>(Test))
		{
			const FString Name = Projectile->GetClass()->GetName();
			const USphereComponent* Sphere = Cast<USphereComponent>(Projectile->GetRootComponent());
			if (!Test.TestNotNull(Name + TEXT(" has a sphere"), Sphere))
			{
				continue;
			}
			Test.TestTrue(Name + TEXT(" hits the world and pawns"), Sphere->IsCollisionEnabled()
				&& Sphere->GetCollisionResponseToChannel(ECC_WorldStatic) == ECR_Block && Sphere->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block);
			Test.TestTrue(Name + TEXT(" passes other projectiles"), Sphere->GetCollisionResponseToChannel(ECC_GameTraceChannel1) == ECR_Ignore);
			Test.TestTrue(Name + TEXT(" blocks no sight"), Sphere->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Ignore);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShootingContentProjectilesTest, "TypicalShooter.Shooting.Content.Projectiles", ShootingTest::Flags)
bool FShootingContentProjectilesTest::RunTest(const FString& Parameters)
{
	ShootingContentTest::CheckProjectiles<AShotProjectile>(*this);
	ShootingContentTest::CheckProjectiles<AGrenadeProjectile>(*this);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShootingContentAbilitiesTest, "TypicalShooter.Shooting.Content.Abilities", ShootingTest::Flags)
bool FShootingContentAbilitiesTest::RunTest(const FString& Parameters)
{
	ShootingContentTest::CheckValid<UAttackGameplayAbility>(*this);
	ShootingContentTest::CheckValid<UGrenadeGameplayAbility>(*this);
	ShootingContentTest::CheckValid<ATargetDummy>(*this);
	return true;
}

#endif
