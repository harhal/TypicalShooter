// Tests of carrying a NeoPlasma core in the hands (NeoPlasma R5-R7) with the player and the core as authored.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Carry/HandsComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameLoop/PlayerLifeComponent.h"
#include "ItemAbilities/ItemAttackAbility.h"
#include "ItemAbilities/JumpGameplayAbility.h"
#include "Movement/SprintGameplayAbility.h"
#include "Shooting/AttackInputComponent.h"
#include "Shield/ShieldCoolingAbility.h"
#include "Tests/NeoPlasmaTestFixture.h"
#include "TypicalShooterCharacter.h"
#include "Weapons/WeaponCoolingAbility.h"

namespace NeoPlasmaCarryTest
{
	/** The player on a floor at the origin, facing +X, a core by the feet. */
	struct FScene
	{
		ShootingTest::FWorldFixture F{ true };
		ACharacter* Player = nullptr;
		UHandsComponent* Hands = nullptr;
		UAbilitySystemComponent* Asc = nullptr;
		TWeakObjectPtr<ANeoPlasmaCore> Core;

		FScene()
		{
			EnemiesTest::SpawnFloor(F);
			Player = SpawnPlayer(FVector(0.0, 0.0, 100.0));
			Hands = UHandsComponent::Find(Player);
			Asc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Player);
			Core = NeoPlasmaTest::Drop(F, FVector(0.0, 120.0, 0.0));
			F.Tick(0.3f);
		}

		ACharacter* SpawnPlayer(const FVector& Location) const
		{
			UClass* Class = LoadClass<ACharacter>(nullptr, TEXT("/Game/Characters/Blueprints/Common/Common/Common/BP_FirstPersonCharacter.BP_FirstPersonCharacter_C"));
			ACharacter* Spawned = F.World->SpawnActor<ACharacter>(Class, FTransform(Location));
			Spawned->SpawnDefaultController();
			return Spawned;
		}

		/** What the player's own arms and hands show: the arms and the weapons in both views (the body itself is always there). */
		bool ShowsWeapon() const
		{
			TInlineComponentArray<USkeletalMeshComponent*> Meshes(Player);
			return Meshes.ContainsByPredicate([this](const USkeletalMeshComponent* Mesh) { return Mesh != Player->GetMesh() && Mesh->IsVisible(); });
		}

		template <class TAbility>
		bool IsAllowed() const { return GetDefault<TAbility>()->DoesAbilitySatisfyTagRequirements(*Asc); }

		bool IsOnFloor() const { return Core.IsValid() && Core->GetActorLocation().Z < 30.0 && Core->GetActorLocation().Z > 10.0; }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNeoPlasmaCarryTakeTest, "TypicalShooter.NeoPlasma.Carry.TakenIntoTheHands", ShootingTest::Flags)
bool FNeoPlasmaCarryTakeTest::RunTest(const FString& Parameters)
{
	const NeoPlasmaCarryTest::FScene S;
	if (!TestNotNull(TEXT("The player has hands"), S.Hands))
	{
		return false;
	}
	TestTrue(TEXT("Shown as something to take"), IPlayerInteractive::Execute_GetInteractionType(S.Core.Get()) == EInteractionType::PickUp);
	TArray<AActor*> InReach;
	S.F.Tick(0.1f);
	S.Player->FindComponentByClass<UInteractionComponent>()->GetOverlapActors(InReach);
	TestTrue(TEXT("... and in reach of E"), InReach.Contains(S.Core.Get()));
	TestTrue(TEXT("The weapon is seen"), S.ShowsWeapon());
	S.Asc->TryActivateAbilityByClass(USprintGameplayAbility::StaticClass());
	TestTrue(TEXT("Taken"), S.Hands->Take(S.Core.Get()));
	TestTrue(TEXT("In the hands"), S.Hands->GetCarried() == S.Core.Get());
	TestFalse(TEXT("Neither the arms nor the weapon are seen"), S.ShowsWeapon());
	TestTrue(TEXT("The body is"), S.Player->GetMesh()->IsVisible());
	TestFalse(TEXT("No weapon"), S.IsAllowed<UItemAttackAbility>());
	TestFalse(TEXT("No cooling of the weapon put away"), S.IsAllowed<UWeaponCoolingAbility>());
	TestTrue(TEXT("The shield is cooled"), S.IsAllowed<UShieldCoolingAbility>());
	TestFalse(TEXT("No sprint"), S.IsAllowed<USprintGameplayAbility>());
	TestTrue(TEXT("A jump is fine"), S.IsAllowed<UJumpGameplayAbility>());
	const FGameplayAbilitySpec* Sprint = S.Asc->FindAbilitySpecFromClass(USprintGameplayAbility::StaticClass());
	TestFalse(TEXT("A sprint under way ended"), Sprint && Sprint->IsActive());

	S.Player->SetActorLocation(FVector(500.0, 0.0, 100.0));
	S.F.Tick(0.3f);
	const FVector Held = S.Core->GetActorLocation() - S.Player->GetActorLocation();
	TestTrue(FString::Printf(TEXT("Goes with the player, in front (%s)"), *Held.ToString()), Held.X > 30.0 && Held.X < 120.0 && FMath::Abs(Held.Y) < 30.0);

	ANeoPlasmaCore* Second = NeoPlasmaTest::Drop(S.F, FVector(500.0, 0.9 * S.Core->Blast.Radius, 0.0));
	TestFalse(TEXT("One at a time"), S.Hands->Take(Second));
	const ACharacter* Other = S.SpawnPlayer(FVector(500.0, -200.0, 100.0));
	TestFalse(TEXT("Not out of another's hands"), UHandsComponent::Find(Other)->Take(S.Core.Get()));

	NeoPlasmaTest::Shoot(*Second);
	S.F.Tick(0.5f);
	TestTrue(TEXT("A blast on the player does not set it off"), S.Core.IsValid() && S.Hands->GetCarried() == S.Core.Get());
	NeoPlasmaTest::Shoot(*NeoPlasmaTest::Drop(S.F, S.Player->GetActorLocation() + FVector(0.0, 0.3 * S.Core->Blast.Radius, 0.0)));
	S.F.Tick(0.5f);
	TestTrue(TEXT("... even one so near that its push knocks it out of the hands (push and stun R18)"), S.Core.IsValid() && !S.Hands->GetCarried());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNeoPlasmaCarryPutDownTest, "TypicalShooter.NeoPlasma.Carry.PutDown", ShootingTest::Flags)
bool FNeoPlasmaCarryPutDownTest::RunTest(const FString& Parameters)
{
	const NeoPlasmaCarryTest::FScene S;
	if (!TestTrue(TEXT("Taken"), S.Hands && S.Hands->Take(S.Core.Get())))
	{
		return false;
	}
	UAttackInputComponent* Input = S.Player->FindComponentByClass<UAttackInputComponent>();
	Input->HandlePressed(EAttackInputID::PrimaryAttack);
	TestFalse(TEXT("Fire empties the hands"), S.Hands->IsFull());
	TestTrue(TEXT("The weapon is back"), S.IsAllowed<UItemAttackAbility>() && S.ShowsWeapon());
	S.F.Tick(0.5f);
	const double Away = S.Core.IsValid() ? FVector::Dist2D(S.Core->GetActorLocation(), S.Player->GetActorLocation()) : 0.0;
	TestTrue(FString::Printf(TEXT("It lies in front on the floor (%.0f cm)"), Away), S.IsOnFloor() && Away > 40.0 && Away < 150.0);
	Input->HandleReleased(EAttackInputID::PrimaryAttack);
	TestFalse(TEXT("Nothing to put down now"), UHandsComponent::RequestPutDown(S.Player));

	// A wall right ahead.
	AActor* Wall = EnemiesTest::SpawnFloor(S.F, FVector(10.0, 300.0, 300.0));
	Wall->SetActorLocation(S.Player->GetActorLocation() + FVector(60.0, 0.0, 0.0));
	TestTrue(TEXT("Taken again"), S.Hands->Take(S.Core.Get()));
	S.Hands->PutDown();
	TestTrue(TEXT("Not through the wall"), S.Core->GetActorLocation().X < Wall->GetActorLocation().X);
	NeoPlasmaTest::Shoot(*S.Core);
	S.F.Tick(0.1f);
	TestFalse(TEXT("On the floor a shot sets it off again"), S.Core.IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNeoPlasmaCarryDropTest, "TypicalShooter.NeoPlasma.Carry.DroppedOnDeath", ShootingTest::Flags)
bool FNeoPlasmaCarryDropTest::RunTest(const FString& Parameters)
{
	const NeoPlasmaCarryTest::FScene S;
	if (!TestTrue(TEXT("Taken"), S.Hands && S.Hands->Take(S.Core.Get())))
	{
		return false;
	}
	UPlayerLifeComponent::Find(S.Player)->Die();
	TestFalse(TEXT("The dead let go"), S.Hands->IsFull());
	S.F.Tick(1.f);
	TestTrue(TEXT("It fell on the floor, whole"), S.IsOnFloor());

	ACharacter* Leaver = S.SpawnPlayer(FVector(1000.0, 0.0, 100.0));
	TestTrue(TEXT("Taken by another"), UHandsComponent::Find(Leaver)->Take(S.Core.Get()));
	Leaver->Destroy();
	S.F.Tick(1.f);
	TestTrue(TEXT("Who leaves the game leaves it"), S.IsOnFloor());
	return true;
}

#endif
