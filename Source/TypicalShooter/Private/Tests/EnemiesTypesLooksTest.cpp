// Tests for the grey box looks of the enemy types (enemy tactics R20): every type has its own accent colour (hues apart; the robots
// share theirs, Docs/ArtDirection.md)
// and glowing accent parts, each type class builds its look around the capsule, its weak spots sit inside visible parts,
// and the imp drone shows its mode (folded wings and a dim tank while stealthy, open wings and a bright tank after).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/Types/EnemyImpDrone.h"
#include "Enemies/Types/EnemyLookComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "GameFramework/Character.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"

namespace EnemiesTypesLooksTest
{
	struct FTypeLook
	{
		const TCHAR* Name;
		UClass* Class;
		FEnemyLook Look;
	};

	/** The type blueprints with their looks: a look is hand-made content. */
	TArray<FTypeLook> AllTypes()
	{
		TArray<FTypeLook> Types;
		const auto Add = [&Types](const TCHAR* Name, UClass* Class)
		{
			if (const AEnemyCharacter* Enemy = Class ? Class->GetDefaultObject<AEnemyCharacter>() : nullptr)
			{
				Types.Add({Name, Class, Enemy->GetLook()->Look});
			}
		};
		Add(TEXT("Shooter"), LoadClass<AEnemyCharacter>(nullptr, EnemyTypesTestContent::ShooterPath));
		for (const TCHAR* Name : EnemyTypesTestContent::GetTypeNames())
		{
			Add(Name, EnemyTypesTestContent::LoadTypeClass(Name));
		}
		return Types;
	}

	/** Robots are one colour and differ by silhouette (Docs/ArtDirection.md). */
	bool IsRobot(const FTypeLook& Type)
	{
		const FStringView Name(Type.Name);
		return Name == TEXT("Shooter") || Name == EnemyTypesTestContent::CyberDog || Name == EnemyTypesTestContent::ImpDrone;
	}

	AEnemyCharacter* Spawn(const ShootingTest::FWorldFixture& F, UClass* Class, const FVector& Location)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		return F.World->SpawnActor<AEnemyCharacter>(Class, Location, FRotator::ZeroRotator, Params);
	}

	/** The type brings a skinned body mesh (the cyber dog): its look is accent lights only. */
	bool HasSkinnedBody(const UClass* Class)
	{
		const ACharacter* Character = Class->GetDefaultObject<ACharacter>();
		return Character->GetMesh() && Character->GetMesh()->GetSkinnedAsset() != nullptr;
	}

	bool InsideSomePart(const FEnemyLook& Look, const FVector& Point)
	{
		return Look.Parts.ContainsByPredicate([&Point](const FEnemyLookPart& Part) { return Part.Contains(Point); });
	}

	bool MeshesFollowGroup(const UEnemyLookComponent& Component, const FName Group, const bool bVisible)
	{
		bool bAny = false;
		for (int32 Index = 0; Index < Component.Look.Parts.Num(); ++Index)
		{
			if (Component.Look.Parts[Index].Group == Group)
			{
				bAny = true;
				if (Component.GetPartMeshes()[Index]->IsVisible() != bVisible)
				{
					return false;
				}
			}
		}
		return bAny;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesLooksColorsTest, "TypicalShooter.Enemies.Types.Looks.Colors", ShootingTest::Flags)
bool FEnemiesTypesLooksColorsTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesLooksTest;
	const TArray<FTypeLook> Types = AllTypes();
	TestEqual(TEXT("Every type blueprint is there"), Types.Num(), EnemyTypesTestContent::GetTypeNames().Num() + 1);
	for (int32 A = 0; A < Types.Num(); ++A)
	{
		const FEnemyLook& Look = Types[A].Look;
		TestTrue(FString::Printf(TEXT("%s has a glowing accent part"), Types[A].Name), Look.Parts.ContainsByPredicate(
			[](const FEnemyLookPart& Part) { return Part.bAccent && Part.Glow > 0.f; }));
		if (!HasSkinnedBody(Types[A].Class))
		{
			TestTrue(FString::Printf(TEXT("%s is built of a body (5+ parts)"), Types[A].Name), Look.Parts.Num() >= 5);
		}
		TestTrue(FString::Printf(TEXT("%s's body is darker than its accent"), Types[A].Name),
			Look.Body.GetLuminance() < 0.5f * Look.Accent.GetLuminance());
		for (int32 B = A + 1; B < Types.Num(); ++B)
		{
			if (IsRobot(Types[A]) && IsRobot(Types[B]))
			{
				continue;
			}
			const float Distance = EnemyLooks::HueDistance(EnemyLooks::Hue(Look.Accent), EnemyLooks::Hue(Types[B].Look.Accent));
			TestTrue(FString::Printf(TEXT("%s and %s accents are apart (%.0f deg)"), Types[A].Name, Types[B].Name, Distance), Distance >= 20.f);
		}
	}
	TestEqual(TEXT("Hue of red"), EnemyLooks::Hue(FLinearColor::Red), 0.f);
	TestEqual(TEXT("Hue of blue"), EnemyLooks::Hue(FLinearColor::Blue), 240.f);
	TestEqual(TEXT("Hue distance wraps"), EnemyLooks::HueDistance(350.f, 10.f), 20.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesLooksBuiltTest, "TypicalShooter.Enemies.Types.Looks.Built", ShootingTest::Flags)
bool FEnemiesTypesLooksBuiltTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesLooksTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	float Y = 0.f;
	for (const FTypeLook& Type : AllTypes())
	{
		AEnemyCharacter* Enemy = Spawn(F, Type.Class, FVector(0.f, Y += 300.f, 120.f));
		UEnemyLookComponent* Look = Enemy ? Enemy->GetLook() : nullptr;
		if (!TestNotNull(FString::Printf(TEXT("%s has a look"), Type.Name), Look))
		{
			continue;
		}
		TestEqual(FString::Printf(TEXT("%s wears its own look"), Type.Name), Look->Look.Accent, Type.Look.Accent);
		TestEqual(FString::Printf(TEXT("%s built every part"), Type.Name), Look->GetPartMeshes().Num(), Type.Look.Parts.Num());
		for (const UStaticMeshComponent* Mesh : Look->GetPartMeshes())
		{
			const USceneComponent* Parent = Mesh->GetAttachParent();
			TestTrue(FString::Printf(TEXT("%s part on the capsule (or a bone of the body) with a mesh"), Type.Name),
				(Parent == Enemy->GetCapsuleComponent() || Parent == Enemy->GetMesh()) && Mesh->GetStaticMesh() != nullptr
				&& Mesh->GetCollisionEnabled() == ECollisionEnabled::NoCollision);
		}
		if (HasSkinnedBody(Type.Class))
		{
			continue; // the head is in the body mesh (BP_Enemy's mannequin, the dog mesh: EnemiesCyberDogBodyTest)
		}
		TArray<UEnemyWeakSpotComponent*> Spots;
		Enemy->GetComponents(Spots);
		for (const UEnemyWeakSpotComponent* Spot : Spots)
		{
			const FVector Local = Enemy->GetActorTransform().InverseTransformPosition(Spot->GetComponentLocation());
			TestTrue(FString::Printf(TEXT("%s's %s is inside a part"), Type.Name, *Spot->GetName()), InsideSomePart(Look->Look, Local));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesLooksDroneModesTest, "TypicalShooter.Enemies.Types.Looks.DroneModes", ShootingTest::Flags)
bool FEnemiesTypesLooksDroneModesTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesLooksTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemyImpDrone* Drone = Cast<AEnemyImpDrone>(Spawn(F, EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::ImpDrone), FVector(0.f, 0.f, 60.f)));
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACharacter* Target = F.World->SpawnActor<ACharacter>(FVector(300.f, 0.f, 100.f), FRotator::ZeroRotator, Params);
	F.Tick(0.2f);
	const UEnemyLookComponent& Look = *Drone->GetLook();
	TestTrue(TEXT("Stealth: folded wings shown"), MeshesFollowGroup(Look, Drone->FoldedWingsGroup, true));
	TestTrue(TEXT("Stealth: open wings hidden"), MeshesFollowGroup(Look, Drone->OpenWingsGroup, false));
	const float StealthGlow = Look.GetGroupGlow(Drone->TankGroup);

	Drone->GetAbilities()->Use(EnemyTags::Ability_TakeOff, Target); // close: takes off
	TestEqual(TEXT("The drone is active"), Drone->GetMode(), EImpDroneMode::Active);
	TestTrue(TEXT("Active: folded wings hidden"), MeshesFollowGroup(Look, Drone->FoldedWingsGroup, false));
	TestTrue(TEXT("Active: open wings shown"), MeshesFollowGroup(Look, Drone->OpenWingsGroup, true));
	TestTrue(TEXT("Active: the tank glows brighter"), Look.GetGroupGlow(Drone->TankGroup) > StealthGlow);
	return true;
}

#endif
