// The presets of the item editor's settings: a button for each, a click picks it.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UItemDefinition;

DECLARE_DELEGATE_OneParam(FOnItemPresetPicked, const UItemDefinition*);

class SItemPresetPicker : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SItemPresetPicker) {}
		SLATE_EVENT(FOnItemPresetPicked, OnPicked)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
};
