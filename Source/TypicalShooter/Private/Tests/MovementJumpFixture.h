// An AI-controlled character that jumps in a bare world, for the tests of jumps.

#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ItemAbilities/JumpGameplayAbility.h"
#include "Movement/MovementAttributeSet.h"
#include "Movement/MovementAttributesComponent.h"
#include "Tests/ItemBuildSlotsFixture.h"
#include "Tests/ShootingTestFixture.h"

namespace MovementJumpTest
{
	/** An inventory with item builds whose only slot, in the centre, is of the role. */
	inline UInventoryComponent* AddInventory(AActor& Owner, const TCHAR* RoleName)
	{
		UInventorySlotLayout* Layout = NewObject<UInventorySlotLayout>();
		Layout->Radius = 2;
		Layout->Slots = { { FHhAxialCoord(0, 0), ItemBuildFixture::Role(RoleName) } };
		UInventoryComponent* Inventory = NewObject<UInventoryComponent>(&Owner);
		Inventory->RegisterComponent();
		Inventory->SetSlots(Layout, { 0 });
		NewObject<UItemBuildComponent>(&Owner)->RegisterComponent();
		return Inventory;
	}

	constexpr int32 JumpInputId = 7;

	/** AI-controlled character above a large floor, with an ASC, movement attributes and the jump ability. */
	struct FJumper
	{
		ACharacter* Character = nullptr;
		UAbilitySystemComponent* Asc = nullptr;
		FGameplayAbilitySpecHandle Jump;

		explicit FJumper(const ShootingTest::FWorldFixture& F)
		{
			AActor* Floor = F.World->SpawnActor<AActor>(FVector(0.f, 0.f, -10.f), FRotator::ZeroRotator);
			UBoxComponent* Box = NewObject<UBoxComponent>(Floor);
			Box->SetBoxExtent(FVector(2000.f, 2000.f, 10.f));
			Box->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
			Floor->SetRootComponent(Box);
			Box->RegisterComponent();
			Box->SetWorldLocation(FVector(0.f, 0.f, -10.f));

			Character = F.World->SpawnActor<ACharacter>(FVector(0.f, 0.f, 150.f), FRotator::ZeroRotator);
			Character->SpawnDefaultController();

			Asc = NewObject<UAbilitySystemComponent>(Character);
			Asc->RegisterComponent();
			Asc->InitAbilityActorInfo(Character, Character);
			Asc->AddSpawnedAttribute(NewObject<UMovementAttributeSet>(Character));
			NewObject<UMovementAttributesComponent>(Character)->RegisterComponent();
			Jump = Asc->GiveAbility(FGameplayAbilitySpec(UJumpGameplayAbility::StaticClass(), 1, JumpInputId));
		}

		UCharacterMovementComponent* Movement() const { return Character->GetCharacterMovement(); }
		float Attribute(const FGameplayAttribute& Attribute) const { return Asc->GetNumericAttribute(Attribute); }
		void SetAttribute(const FGameplayAttribute& Attribute, const float Value) const { Asc->SetNumericAttributeBase(Attribute, Value); }
		bool Press() const { Asc->AbilityLocalInputPressed(JumpInputId); return Asc->FindAbilitySpecFromHandle(Jump)->IsActive(); }
		void Release() const { Asc->AbilityLocalInputReleased(JumpInputId); }
	};
}

#endif
