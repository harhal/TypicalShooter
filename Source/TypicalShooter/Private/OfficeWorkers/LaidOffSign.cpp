#include "OfficeWorkers/LaidOffSign.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/DataValidation.h"

ALaidOffSign::ALaidOffSign()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Text = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Text"));
	Text->SetupAttachment(GetRootComponent());
}

void ALaidOffSign::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (Player && Player->IsLocalController() && Player->PlayerCameraManager)
	{
		const FVector ToViewer = Player->PlayerCameraManager->GetCameraLocation() - Text->GetComponentLocation();
		Text->SetWorldRotation(FRotator(0.0, ToViewer.Rotation().Yaw, 0.0));
	}
}

#if WITH_EDITOR
EDataValidationResult ALaidOffSign::IsDataValid(FDataValidationContext& Context) const
{
	const bool bValid = InitialLifeSpan > 0.f && !Text->Text.IsEmpty();
	if (!bValid)
	{
		Context.AddError(INVTEXT("The sign says nothing or never goes out: Text, Initial Life Span."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), bValid ? EDataValidationResult::Valid : EDataValidationResult::Invalid);
}
#endif
