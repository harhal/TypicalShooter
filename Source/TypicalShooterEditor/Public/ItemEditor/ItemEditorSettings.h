// Texts, layout and look of the item editor (ItemUpgrades R31): Project Settings -> Game -> Item Editor.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "ItemEditorSettings.generated.h"

class UItemDefinition;

UENUM()
enum class EItemEditorText : uint8
{
	Asset,
	AssetCategory,
	Title,
	OwnPorts,
	/** {0} = its number. */
	PortLayout,
	PortsHint,
	NoBuild,
	NoPort,
	RolesSection,
	ResourcesSection,
	SetPortUndo,
	NoProblems,
	PresetTitle
};

/** The value's name is the id of the tab in the saved layout: renaming one needs a new Layout name. */
UENUM()
enum class EItemEditorTab : uint8
{
	Ports,
	Problems,
	Details
};

/** What a new item starts from (ItemUpgrades R33). */
USTRUCT()
struct FItemEditorPreset
{
	GENERATED_BODY()

	UPROPERTY(Config, EditAnywhere, Category = "Preset")
	FText Name;

	/** An item of the game; the new one gets its data without the name, the description and the icon. */
	UPROPERTY(Config, EditAnywhere, Category = "Preset")
	TSoftObjectPtr<UItemDefinition> Item;
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Item Editor"))
class TYPICALSHOOTEREDITOR_API UItemEditorSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	static const UItemEditorSettings& Get() { return *GetDefault<UItemEditorSettings>(); }
	static const FText& GetText(EItemEditorText Text);

	/** Offered for a new item in the content browser, in this order. */
	UPROPERTY(Config, EditAnywhere, Category = "New Item", meta = (TitleProperty = "Name"))
	TArray<FItemEditorPreset> Presets;

	/** Name of a new asset until the user types another one. */
	UPROPERTY(Config, EditAnywhere, Category = "New Item")
	FString NewAssetName;

	/** Id of the window for the editor. */
	UPROPERTY(Config, EditAnywhere, Category = "Window")
	FName Toolkit;

	/** Name of the layout saved in the editor's ini; change it when the tabs change. */
	UPROPERTY(Config, EditAnywhere, Category = "Window")
	FName Layout;

	UPROPERTY(Config, EditAnywhere, Category = "Window")
	TMap<EItemEditorTab, FText> Tabs;

	UPROPERTY(Config, EditAnywhere, Category = "Window")
	TMap<EItemEditorText, FText> Texts;

	/** Of the window for the ports and the problems, of this column for the problems. */
	UPROPERTY(Config, EditAnywhere, Category = "Window", meta = (ClampMin = 0, ClampMax = 1))
	float PortsShare = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Window", meta = (ClampMin = 0, ClampMax = 1))
	float ProblemsShare = 0.f;

	/** Of the assets in the content browser and the window's tab. */
	UPROPERTY(Config, EditAnywhere, Category = "Window")
	FLinearColor AssetColor = FLinearColor::White;

	/** Centre to corner. */
	UPROPERTY(Config, EditAnywhere, Category = "Ports", meta = (ClampMin = 1))
	float HexSize = 1.f;

	/** The middle that belongs to no face, share of the way to it; the item's icon lies there. */
	UPROPERTY(Config, EditAnywhere, Category = "Ports", meta = (ClampMin = 0, ClampMax = 1))
	float MiddleShare = 0.f;

	/** Where the name of a port stands, share of the way to its face. */
	UPROPERTY(Config, EditAnywhere, Category = "Ports", meta = (ClampMin = 0, ClampMax = 1))
	float NameShare = 0.f;

	/** Side of the icon. */
	UPROPERTY(Config, EditAnywhere, Category = "Ports", meta = (ClampMin = 0))
	float IconSize = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Ports")
	FLinearColor NoPortColor = FLinearColor::Black;

	UPROPERTY(Config, EditAnywhere, Category = "Ports")
	FLinearColor ResourceColor = FLinearColor::White;

	UPROPERTY(Config, EditAnywhere, Category = "Ports")
	FLinearColor MiddleColor = FLinearColor::Black;

	UPROPERTY(Config, EditAnywhere, Category = "Ports")
	FLinearColor LineColor = FLinearColor::White;

	UPROPERTY(Config, EditAnywhere, Category = "Ports")
	FLinearColor NameColor = FLinearColor::White;

	/** Of the lines, of the outline of the face under the mouse. */
	UPROPERTY(Config, EditAnywhere, Category = "Ports", meta = (ClampMin = 0))
	float LineWidth = 1.f;

	UPROPERTY(Config, EditAnywhere, Category = "Ports", meta = (ClampMin = 0))
	float HoveredLineWidth = 1.f;
};
