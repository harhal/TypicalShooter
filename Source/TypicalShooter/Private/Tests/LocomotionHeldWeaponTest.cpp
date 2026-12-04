// Weapon held in the hands (Docs/Features/Locomotion.md, iteration 4): the anim set names the held weapon mesh and the
// hand socket; the action component attaches a copy to the full body mesh (hidden from the owner) and to each first
// person mesh (seen only by the owner).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/CharacterActionAnimComponent.h"
#include "Animation/CharacterAnimSet.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Tests/LocomotionTestFixture.h"

namespace LocomotionHeldWeaponTest
{
	TArray<USkeletalMeshComponent*> WeaponsOn(const USkeletalMeshComponent* Parent, const USkeletalMesh* Weapon)
	{
		TArray<USkeletalMeshComponent*> Found;
		for (USceneComponent* Child : Parent->GetAttachChildren())
		{
			USkeletalMeshComponent* Mesh = Cast<USkeletalMeshComponent>(Child);
			if (Mesh && Mesh->GetSkeletalMeshAsset() == Weapon)
			{
				Found.Add(Mesh);
			}
		}
		return Found;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionHeldWeaponTest, "TypicalShooter.Locomotion.Actions.HeldWeapon", ShootingTest::Flags)
bool FLocomotionHeldWeaponTest::RunTest(const FString& Parameters)
{
	using namespace LocomotionHeldWeaponTest;
	const ShootingTest::FWorldFixture F(true);
	const LocomotionTest::FRunner R(F);
	R.Character->GetMesh()->SetOwnerNoSee(true); // like the player's body
	USkeletalMeshComponent* Arms = NewObject<USkeletalMeshComponent>(R.Character);
	Arms->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
	Arms->SetupAttachment(R.Character->GetMesh());
	Arms->RegisterComponent();

	USkeletalMesh* Rifle = NewObject<USkeletalMesh>();
	UCharacterAnimSet* Set = NewObject<UCharacterAnimSet>();
	Set->HeldWeaponMesh = Rifle;
	Set->HeldWeaponSocket = TEXT("HandGrip_R");
	UCharacterActionAnimComponent* Actions = NewObject<UCharacterActionAnimComponent>(R.Character);
	Actions->AnimSet = Set;
	Actions->RegisterComponent();

	const TArray<USkeletalMeshComponent*> Body = WeaponsOn(R.Character->GetMesh(), Rifle);
	if (TestEqual(TEXT("One weapon on the full body"), Body.Num(), 1))
	{
		TestEqual(TEXT("In the hand socket"), Body[0]->GetAttachSocketName(), FName(TEXT("HandGrip_R")));
		TestTrue(TEXT("Hidden from the owner"), Body[0]->bOwnerNoSee);
	}
	const TArray<USkeletalMeshComponent*> FirstPerson = WeaponsOn(Arms, Rifle);
	if (TestEqual(TEXT("One weapon on the first person arms"), FirstPerson.Num(), 1))
	{
		TestTrue(TEXT("Seen only by the owner"), FirstPerson[0]->bOnlyOwnerSee);
		TestEqual(TEXT("Drawn as first person"), FirstPerson[0]->FirstPersonPrimitiveType, EFirstPersonPrimitiveType::FirstPerson);
	}
	return true;
}

#endif
