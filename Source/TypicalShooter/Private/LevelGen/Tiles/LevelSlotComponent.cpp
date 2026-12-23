#include "LevelGen/Tiles/LevelSlotComponent.h"

#include "Components/ArrowComponent.h"
#include "Engine/World.h"
#include "LevelGen/Tiles/LevelTilePreviewSettings.h"

int32 ULevelSlotComponent::MakeKinds(const std::initializer_list<ELevelSlotKind> List)
{
	int32 Mask = 0;
	for (const ELevelSlotKind Kind : List)
	{
		Mask |= 1 << static_cast<int32>(Kind);
	}
	return Mask;
}

void ULevelSlotComponent::OnRegister()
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
		Arrow->ArrowColor = ULevelTilePreviewSettings::Get().SlotArrowColor;
		Arrow->ArrowSize = ULevelTilePreviewSettings::Get().PointArrowSize;
		Arrow->CreationMethod = CreationMethod;
		Arrow->RegisterComponentWithWorld(GetWorld());
	}
#endif
}
