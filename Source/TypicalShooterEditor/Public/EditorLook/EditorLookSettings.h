// Distances of the project's own editor windows: Project Settings -> Game -> Editor Look.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "EditorLookSettings.generated.h"

UENUM()
enum class EEditorSpace : uint8
{
	None,
	Tiny,
	Small,
	Medium,
	Normal,
	Wide,
	Huge
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Editor Look"))
class TYPICALSHOOTEREDITOR_API UEditorLookSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	static const UEditorLookSettings& Get() { return *GetDefault<UEditorLookSettings>(); }

	/** Pixels of every distance. */
	UPROPERTY(Config, EditAnywhere, Category = "Spacing")
	TMap<EEditorSpace, float> Spaces;
};
