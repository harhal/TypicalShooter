// Texts, sizes and colours of the balance lab's window: Project Settings -> Game -> Balance Lab Look.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Layout/Margin.h"
#include "Styling/CoreStyle.h"
#include "BalanceLabLookSettings.generated.h"

UENUM()
enum class EBalanceText : uint8
{
	Never,
	LosesAtEnd,
	LosesAtStart,
	Needs,
	HoldsUpTo,
	HoldsEverywhere,
	CurrentName,
	RememberedName,
	Ends,
	MenuSection,
	MenuEntry,
	MenuEntryTip,
	TabTitle,
	SpreadLow,
	SpreadMedian,
	SpreadHigh,
	HealthLine,
	HoverX,
	HoverValue,
	HoverSetup,
	ShotsFormat,
	TimeFormat,
	CostFormat,
	EnemyColumn,
	HealthColumn,
	BodyShotsColumn,
	BodyTimeColumn,
	HeadShotsColumn,
	HeadTimeColumn,
	CostColumn,
	GrenadesColumn,
	Accuracy,
	AccuracyTip,
	Headshots,
	HeadshotsTip,
	EnemyAccuracy,
	EnemyAccuracyTip,
	Grenade,
	GrenadeTargetsTip,
	Shield,
	Remember,
	RememberTip,
	By,
	TableTitle,
	Pellets,
	SaveCsv,
	SaveCsvTip,
	SetupRow,
	Forget,
	Preset,
	SavePreset,
	SavePresetTip,
	Roll,
	RollTip,
	SpreadTip,
	Spread,
	Missing
};

USTRUCT()
struct FBalanceLabFont
{
	GENERATED_BODY()

	/** Of the engine's default font: Regular, Bold... */
	UPROPERTY(Config, EditAnywhere, Category = "Font")
	FName Typeface;

	UPROPERTY(Config, EditAnywhere, Category = "Font", meta = (ClampMin = 1))
	int32 Size = 1;

	FSlateFontInfo Get() const { return FCoreStyle::GetDefaultFontStyle(Typeface, Size); }
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Balance Lab Look"))
class TYPICALSHOOTEREDITOR_API UBalanceLabLookSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	static const UBalanceLabLookSettings& Get() { return *GetDefault<UBalanceLabLookSettings>(); }

	/** Everything the window says; {0}, {1}... are filled in. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	TMap<EBalanceText, FText> Texts;

	/** Id of the tab in the saved editor layouts. */
	UPROPERTY(Config, EditAnywhere, Category = "Menu")
	FName TabName;

	/** Editor menu with the entry of the window, and its section. */
	UPROPERTY(Config, EditAnywhere, Category = "Menu")
	FName Menu;

	UPROPERTY(Config, EditAnywhere, Category = "Menu")
	FName MenuSection;

	/** Share of the window for the setup, the rest is for the chart. */
	UPROPERTY(Config, EditAnywhere, Category = "Window", meta = (ClampMin = 0, ClampMax = 1))
	float SetupsShare = 0.f;

	/** Row of a slider: its name, its value. */
	UPROPERTY(Config, EditAnywhere, Category = "Window", meta = (ClampMin = 0))
	float SliderNameWidth = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Window", meta = (ClampMin = 0))
	float SliderValueWidth = 0.f;

	/** A drag recalculates only when the value changes by this much. */
	UPROPERTY(Config, EditAnywhere, Category = "Window", meta = (ClampMin = 0, ClampMax = 1))
	float SliderStep = 0.f;

	/** Width of a number field. */
	UPROPERTY(Config, EditAnywhere, Category = "Window", meta = (ClampMin = 0))
	float NumberWidth = 0.f;

	/** Highest numbers of the fields. */
	UPROPERTY(Config, EditAnywhere, Category = "Window", meta = (ClampMin = 1))
	int32 MaxGrenadeTargets = 1;

	UPROPERTY(Config, EditAnywhere, Category = "Window", meta = (ClampMin = 1))
	int32 MaxPellets = 1;

	/** Line in the colour of a setup. */
	UPROPERTY(Config, EditAnywhere, Category = "Window")
	FVector2f SwatchSize = FVector2f::ZeroVector;

	/** Name of the edited setup, of the remembered ones. */
	UPROPERTY(Config, EditAnywhere, Category = "Window")
	FBalanceLabFont EditedFont;

	UPROPERTY(Config, EditAnywhere, Category = "Window")
	FBalanceLabFont RememberedFont;

	/** The table scrolls above this height. */
	UPROPERTY(Config, EditAnywhere, Category = "Window", meta = (ClampMin = 0))
	float KillTableHeight = 0.f;

	/** Lines of the setups, the edited one first; as many setups as colours can be shown. Told apart in every pair, also by the colour blind. */
	UPROPERTY(Config, EditAnywhere, Category = "Chart")
	TArray<FColor> SetupColors;

	/** The line of the player's health. */
	UPROPERTY(Config, EditAnywhere, Category = "Chart")
	FLinearColor ThresholdColor = FLinearColor::White;

	UPROPERTY(Config, EditAnywhere, Category = "Chart")
	FLinearColor GridColor = FLinearColor::White;

	/** Labels of the axes. */
	UPROPERTY(Config, EditAnywhere, Category = "Chart")
	FLinearColor InkColor = FLinearColor::White;

	/** Lines of the random setups. */
	UPROPERTY(Config, EditAnywhere, Category = "Chart")
	FLinearColor SpreadColor = FLinearColor::White;

	UPROPERTY(Config, EditAnywhere, Category = "Chart")
	FBalanceLabFont ChartFont;

	/** Desired size of the chart. */
	UPROPERTY(Config, EditAnywhere, Category = "Chart")
	FVector2D ChartSize = FVector2D::ZeroVector;

	/** Room for the labels around the plot. */
	UPROPERTY(Config, EditAnywhere, Category = "Chart")
	FMargin ChartLabels;

	/** Healths of the player the plot is high; higher damage leaves it: how far past death does not matter. */
	UPROPERTY(Config, EditAnywhere, Category = "Chart", meta = (ClampMin = 1))
	float HealthsShown = 1.f;

	/** Height of the plot over the highest value of the other measures. */
	UPROPERTY(Config, EditAnywhere, Category = "Chart", meta = (ClampMin = 1))
	float Headroom = 1.f;

	/** About so many grid lines up to the highest value. */
	UPROPERTY(Config, EditAnywhere, Category = "Chart", meta = (ClampMin = 1))
	float GridLines = 1.f;

	/** Round distances between them, ascending; the last one is the next power of the first. */
	UPROPERTY(Config, EditAnywhere, Category = "Chart")
	TArray<float> GridSteps;

	UPROPERTY(Config, EditAnywhere, Category = "Chart", meta = (ClampMin = 0))
	float CurveWidth = 1.f;

	/** Of the middle line of the random setups. */
	UPROPERTY(Config, EditAnywhere, Category = "Chart", meta = (ClampMin = 0))
	float MedianWidth = 1.f;

	UPROPERTY(Config, EditAnywhere, Category = "Chart", meta = (ClampMin = 0))
	float DotSize = 0.f;

	/** Labels from their points: a value of the left axis, a point of the lower one, its name. */
	UPROPERTY(Config, EditAnywhere, Category = "Chart")
	FVector2f ValueLabelOffset = FVector2f::ZeroVector;

	UPROPERTY(Config, EditAnywhere, Category = "Chart")
	FVector2f TickLabelOffset = FVector2f::ZeroVector;

	UPROPERTY(Config, EditAnywhere, Category = "Chart")
	FVector2f AxisNameOffset = FVector2f::ZeroVector;

	/** The player's health, the limit of the edited setup. */
	UPROPERTY(Config, EditAnywhere, Category = "Chart")
	FVector2f HealthLabelOffset = FVector2f::ZeroVector;

	UPROPERTY(Config, EditAnywhere, Category = "Chart")
	FVector2f LimitLabelOffset = FVector2f::ZeroVector;

	/** Label of a spread line: height above its last point, width of a letter. */
	UPROPERTY(Config, EditAnywhere, Category = "Chart", meta = (ClampMin = 0))
	float SpreadLabelRise = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Chart", meta = (ClampMin = 0))
	float SpreadLetterWidth = 0.f;

	/** In the Saved folder of the project. */
	UPROPERTY(Config, EditAnywhere, Category = "CSV")
	FString CsvFolder;

	/** After the time of the export. */
	UPROPERTY(Config, EditAnywhere, Category = "CSV")
	FString CurvesFileSuffix;

	UPROPERTY(Config, EditAnywhere, Category = "CSV")
	FString KillsFileSuffix;

	UPROPERTY(Config, EditAnywhere, Category = "CSV")
	FString CsvSeparator;

	/** Around names, doubled inside them. */
	UPROPERTY(Config, EditAnywhere, Category = "CSV")
	FString CsvQuote;

	/** Low, median, high. */
	UPROPERTY(Config, EditAnywhere, Category = "CSV")
	TArray<FString> SpreadColumns;

	/** Headers of the kill table in its order. */
	UPROPERTY(Config, EditAnywhere, Category = "CSV")
	TArray<FString> KillColumns;

	/** Where a saved preset goes and its first name (Docs/ContentLayout.md). */
	UPROPERTY(Config, EditAnywhere, Category = "Presets")
	FString PresetFolder;

	UPROPERTY(Config, EditAnywhere, Category = "Presets")
	FString NewPresetName;
};

namespace BalanceText
{
	inline const FText& Get(const EBalanceText Text)
	{
		const FText* Found = UBalanceLabLookSettings::Get().Texts.Find(Text);
		return Found ? *Found : FText::GetEmpty();
	}
}
