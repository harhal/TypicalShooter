// The edited setup of the balance lab: load / save a preset, its properties, random setups (BalanceLab R13-R17).

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class FBalanceLabModel;
class IDetailsView;

class SBalanceSetupPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SBalanceSetupPanel) {}
	SLATE_END_ARGS()

	/** Model outlives the panel. */
	void Construct(const FArguments& InArgs, FBalanceLabModel& InModel);

private:
	TSharedRef<SWidget> MakePresetRow();
	TSharedRef<SWidget> MakeRandomRow();
	TSharedRef<IDetailsView> MakeDetails(UObject& Object, TFunction<void()> OnChanged) const;
	void LoadPreset(const struct FAssetData& Asset);
	void SavePreset();

	FBalanceLabModel* Model = nullptr;
	TSharedPtr<IDetailsView> Setup;
	TSharedPtr<IDetailsView> Randomizer;
	/** Asset the edited setup was loaded from or saved to. */
	FString PresetPath;
};
