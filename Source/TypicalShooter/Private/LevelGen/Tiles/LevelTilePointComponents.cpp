#include "LevelGen/Tiles/LevelTilePointComponents.h"

#include "Algo/Sort.h"
#include "Components/ArrowComponent.h"
#include "Engine/World.h"
#include "ItemsContainer.h"
#include "LevelGen/States/LevelPowerLampsComponent.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "LevelGen/Tiles/LevelTilePreviewSettings.h"
#include "Misc/DataValidation.h"

void ULevelTilePointComponent::OnRegister()
{
	Super::OnRegister();
#if WITH_EDITORONLY_DATA
	const UWorld* World = GetWorld();
	if (!Arrow && GetOwner() && World && !World->IsGameWorld())
	{
		Arrow = NewObject<UArrowComponent>(GetOwner(), NAME_None, RF_Transient | RF_TextExportTransient);
		Arrow->SetupAttachment(this);
		Arrow->SetIsVisualizationComponent(true);
		Arrow->bIsEditorOnly = true;
		Arrow->ArrowColor = GetArrowColor();
		Arrow->ArrowSize = ULevelTilePreviewSettings::Get().PointArrowSize;
		Arrow->CreationMethod = CreationMethod;
		Arrow->RegisterComponentWithWorld(GetWorld());
	}
#endif
}

FColor ULevelRewardPointComponent::GetArrowColor() const
{
	return ULevelTilePreviewSettings::Get().RewardArrowColor;
}

FColor ULevelSpawnPointComponent::GetArrowColor() const
{
	return ULevelTilePreviewSettings::Get().SpawnArrowColor;
}

#if WITH_EDITOR
EDataValidationResult ULevelRewardPointComponent::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult Result = Super::IsDataValid(Context);
	if (ContainerClass.IsNull())
	{
		Context.AddError(INVTEXT("A reward point needs the container it gives out (ContainerClass)."));
		return EDataValidationResult::Invalid;
	}
	return Result;
}
#endif

ULevelStateComponent& ULevelRewardPointComponent::GetStates()
{
	if (!States)
	{
		States = NewObject<ULevelStateComponent>(GetOwner(), NAME_None, RF_Transient);
		States->SupportedStates = TileStates::MakeStates({ETileState::AwaitingPower});
		States->LinkOffset = GetOwner()->GetActorTransform().InverseTransformPosition(GetComponentLocation()) + FVector(0.0, 0.0, LinkHeight);
		States->RegisterComponent();
		States->SetNeedsPower(true);
	}
	return *States;
}

ULevelPowerLampsComponent* ULevelRewardPointComponent::FindPowerLamps() const
{
	TInlineComponentArray<ULevelPowerLampsComponent*> Rows(GetOwner());
	const FVector Here = GetComponentLocation();
	Algo::SortBy(Rows, [&Here](const ULevelPowerLampsComponent* Row) { return FVector::DistSquared(Row->GetComponentLocation(), Here); });
	return Rows.IsEmpty() ? nullptr : Rows[0];
}

AItemsContainer* ULevelRewardPointComponent::ActivateReward(const FLevelRewardSettings& Settings)
{
	if (!bActivated && GetOwner())
	{
		bActivated = true;
		Container = LevelRewards::SpawnContainer(*GetOwner(), ContainerClass, FTransform(GetComponentRotation(), GetComponentLocation()), Settings);
		OnActivated.Broadcast(Container);
	}
	return Container;
}
