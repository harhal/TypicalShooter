// Project-wide HUD / inventory UI style (Project Settings -> Game -> HUD Style): palette and fonts.
// Widgets read it through HudStyle::Color / HudStyle::Font (HudStyle.h). Palette follows Docs/ArtDirection.md.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "HudStyleSettings.generated.h"

/** Named palette entries. */
UENUM(BlueprintType)
enum class EHudColor : uint8
{
	Panel,       // panel fill
	Frame,       // panel frame / outlines
	Text,        // primary text
	TextDim,     // secondary text, unreached / disabled
	Player,      // the player's own state: health, ammo, cursor, crosshair
	Interactive, // things to press / choose: selection, interaction targets, key hints
	Danger,      // low health, empty, cooldown
	Hell,        // dark crimson accent
};

/** Text roles; each has its own size and typeface. */
UENUM(BlueprintType)
enum class EHudFont : uint8
{
	Tiny,    // labels inside inventory cells / power grid marks
	Small,   // hints, secondary lines
	Body,    // list rows, info text
	Heading, // item names, panel titles
	Counter, // big HUD numbers
};

USTRUCT(BlueprintType)
struct FHudFontRole
{
	GENERATED_BODY()

	UPROPERTY(Config, EditAnywhere, Category = "Font", meta = (ClampMin = "1"))
	float Size = 0.f;

	/** Typeface name in the composite font ("Regular", "Bold", ...). */
	UPROPERTY(Config, EditAnywhere, Category = "Font")
	FName Typeface;
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "HUD Style"))
class TYPICALSHOOTER_API UHudStyleSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	FLinearColor GetColor(EHudColor Color) const;
	const FHudFontRole& GetFontRole(EHudFont Role) const;

	UPROPERTY(Config, EditAnywhere, Category = "Palette") FLinearColor Panel = FLinearColor::Black;
	UPROPERTY(Config, EditAnywhere, Category = "Palette") FLinearColor Frame = FLinearColor::Black;
	UPROPERTY(Config, EditAnywhere, Category = "Palette") FLinearColor Text = FLinearColor::Black;
	UPROPERTY(Config, EditAnywhere, Category = "Palette") FLinearColor TextDim = FLinearColor::Black;
	UPROPERTY(Config, EditAnywhere, Category = "Palette") FLinearColor Player = FLinearColor::Black;
	UPROPERTY(Config, EditAnywhere, Category = "Palette") FLinearColor Interactive = FLinearColor::Black;
	UPROPERTY(Config, EditAnywhere, Category = "Palette") FLinearColor Danger = FLinearColor::Black;
	UPROPERTY(Config, EditAnywhere, Category = "Palette") FLinearColor Hell = FLinearColor::Black;

	/** Health at or below this fraction of max is shown in the danger colour. */
	UPROPERTY(Config, EditAnywhere, Category = "Thresholds", meta = (ClampMin = "0", ClampMax = "1"))
	float LowHealthFraction = 0.f;

	/** Greyscale pixel frame (UTexture2D, 9-slice), tinted per use with a palette colour (HudStyle::FrameBrush). */
	UPROPERTY(Config, EditAnywhere, Category = "Frame", meta = (AllowedClasses = "/Script/Engine.Texture2D"))
	FSoftObjectPath FrameTexture;

	/** Greyscale pointy-top hex "seal" drawn under every inventory cell (HudStyle::CellBrush), tinted by the grid. */
	UPROPERTY(Config, EditAnywhere, Category = "Frame", meta = (AllowedClasses = "/Script/Engine.Texture2D"))
	FSoftObjectPath CellTexture;

	/** Frame texture side and its 9-slice margin, texture pixels. */
	UPROPERTY(Config, EditAnywhere, Category = "Frame", meta = (ClampMin = "1"))
	int32 FrameSize = 0;

	UPROPERTY(Config, EditAnywhere, Category = "Frame", meta = (ClampMin = "0"))
	int32 FrameSlice = 0;

	/** Screen pixels per frame texture pixel. */
	UPROPERTY(Config, EditAnywhere, Category = "Frame", meta = (ClampMin = "1"))
	int32 FrameScale = 0;

	/** Pixel font (UFont). Unset or not loadable = the engine default font. */
	UPROPERTY(Config, EditAnywhere, Category = "Fonts", meta = (AllowedClasses = "/Script/Engine.Font"))
	FSoftObjectPath FontFamily;

	/** Font size at which a pixel of the font is one screen pixel (at 1080p). Role sizes are multiples of it, so that all
	 *  strokes are equally thick. */
	UPROPERTY(Config, EditAnywhere, Category = "Fonts", meta = (ClampMin = "0.1"))
	float FontGridSize = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Fonts") FHudFontRole Tiny;
	UPROPERTY(Config, EditAnywhere, Category = "Fonts") FHudFontRole Small;
	UPROPERTY(Config, EditAnywhere, Category = "Fonts") FHudFontRole Body;
	UPROPERTY(Config, EditAnywhere, Category = "Fonts") FHudFontRole Heading;
	UPROPERTY(Config, EditAnywhere, Category = "Fonts") FHudFontRole Counter;

	/** Text of the health counter: {0} = health, {1} = max health. */
	UPROPERTY(Config, EditAnywhere, Category = "Text")
	FText HealthFormat;

	/** Tint of the icon of a spent item (a discharged battery). */
	UPROPERTY(Config, EditAnywhere, Category = "Items")
	FLinearColor SpentItemTint = FLinearColor::White;

	/** Order of the key bindings screen on the viewport, higher = on top (the other screens: Game Loop). */
	UPROPERTY(Config, EditAnywhere, Category = "Layers")
	int32 KeyBindingsLayer = 0;
};
