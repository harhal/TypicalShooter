// Character preview of the inventory screen (InventoryUI R-S4): captures only the character, from the front, and leaves
// nothing behind when closed. Bare game world, nothing is rendered.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Tests/ShootingTestFixture.h"
#include "UI/CharacterSheet/CharacterPreviewComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryCharacterPreviewTest, "TypicalShooter.Inventory.UI.CharacterPreview", ShootingTest::Flags)
bool FInventoryCharacterPreviewTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	ACharacter* Character = F.World->SpawnActor<ACharacter>(FVector(100.f, 200.f, 300.f), FRotator(0.f, 90.f, 0.f));
	if (!TestNotNull(TEXT("Character"), Character))
	{
		return false;
	}
	const int32 NumComponents = Character->GetComponents().Num();

	UCharacterPreviewComponent* Preview = UCharacterPreviewComponent::Open(*Character, FIntPoint(112, 150));
	TestTrue(TEXT("Draws into its own target"), Preview->TextureTarget && Preview->TextureTarget->SizeX == 112 && Preview->TextureTarget->SizeY == 150);
	TestEqual(TEXT("Pixelated"), Preview->TextureTarget->Filter.GetValue(), TF_Nearest);
	TestEqual(TEXT("Sees only listed things"), Preview->PrimitiveRenderMode, ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList);
	TestTrue(TEXT("the character"), Preview->ShowOnlyComponents.Contains(Character->GetMesh()));
	TestTrue(TEXT("Stands in front of it"), FVector::DotProduct(Preview->GetComponentLocation() - Character->GetActorLocation(), Character->GetActorForwardVector()) > 100.f);
	TestTrue(TEXT("and looks at it"), FVector::DotProduct(Preview->GetForwardVector(), Character->GetActorForwardVector()) < -0.99f);

	TArray<UPointLightComponent*> Lights;
	Character->GetComponents(Lights);
	TestTrue(TEXT("Has lights"), Lights.Num() > 0);
	for (const UPointLightComponent* Light : Lights)
	{
		TestTrue(TEXT("that do not light the level"), !Light->LightingChannels.bChannel0 && Light->LightingChannels.bChannel2);
	}
	TestTrue(TEXT("but the body"), Character->GetMesh()->LightingChannels.bChannel2);

	Preview->Close();
	TestEqual(TEXT("Nothing is left after closing"), Character->GetComponents().Num(), NumComponents);
	TestFalse(TEXT("The body is lit as before"), Character->GetMesh()->LightingChannels.bChannel2);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
