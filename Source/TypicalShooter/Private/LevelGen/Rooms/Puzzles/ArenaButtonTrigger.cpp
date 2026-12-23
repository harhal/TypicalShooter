#include "LevelGen/Rooms/Puzzles/ArenaButtonTrigger.h"

#include "Components/SphereComponent.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "Misc/DataValidation.h"

AArenaButtonTrigger::AArenaButtonTrigger()
{
	Kind = EArenaTriggerKind::Button;
	InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));
	InteractionSphere->SetupAttachment(RootComponent);
	InteractionSphere->SetUsingAbsoluteScale(true);
	InteractionSphere->SetCollisionObjectType(ECC_GameTraceChannel2);
	InteractionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractionSphere->SetCollisionResponseToChannel(ECC_GameTraceChannel2, ECR_Overlap);
}

void AArenaButtonTrigger::Interact_Implementation(EInteractionType InteractionType)
{
	if (HasAuthority() && !IsCounted())
	{
		OnUsed();
	}
}

FText AArenaButtonTrigger::GetInteractionName_Implementation() const
{
	return IsCounted() ? FText::Format(PressedNameFormat, DisplayName) : States->AddStateTo(DisplayName);
}

#if WITH_EDITOR
EDataValidationResult AArenaButtonTrigger::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult Result = Super::IsDataValid(Context);
	if (DisplayName.IsEmpty() || PressedNameFormat.IsEmpty())
	{
		Context.AddError(INVTEXT("A button needs its names in the interaction list (DisplayName, PressedNameFormat)."));
		return EDataValidationResult::Invalid;
	}
	return Result;
}
#endif
