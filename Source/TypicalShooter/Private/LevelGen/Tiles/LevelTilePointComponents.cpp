#include "LevelGen/Tiles/LevelTilePointComponents.h"

#include "Components/ArrowComponent.h"
#include "Engine/World.h"
#include "ItemsContainer.h"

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
		Arrow->ArrowSize = 0.5f;
		Arrow->CreationMethod = CreationMethod;
		Arrow->RegisterComponentWithWorld(GetWorld());
	}
#endif
}

ULevelRewardPointComponent::ULevelRewardPointComponent()
{
	ContainerClass = LevelRewards::GetDefaultContainerClass();
}

AItemsContainer* ULevelRewardPointComponent::Activate(const FLevelRewardSettings& Settings)
{
	if (!bActivated && GetOwner())
	{
		bActivated = true;
		Container = LevelRewards::SpawnContainer(*GetOwner(), ContainerClass, FTransform(GetComponentRotation(), GetComponentLocation()), Settings);
		OnActivated.Broadcast(Container);
	}
	return Container;
}
