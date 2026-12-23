// Colours of a level theme (Run R15, BiomeSettings R4): handed to the pieces' materials as vector parameters Theme.*.

#pragma once

#include "CoreMinimal.h"
#include "LevelThemeColors.generated.h"

class UMaterialInstanceDynamic;

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelThemeColors
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme", meta = (InlineEditConditionToggle))
	bool bBaseColor = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme", meta = (EditCondition = "bBaseColor"))
	FLinearColor BaseColor = FLinearColor::Gray;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme", meta = (InlineEditConditionToggle))
	bool bAccentColor = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme", meta = (EditCondition = "bAccentColor"))
	FLinearColor AccentColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme", meta = (InlineEditConditionToggle))
	bool bEmissiveColor = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme", meta = (EditCondition = "bEmissiveColor"))
	FLinearColor EmissiveColor = FLinearColor::Black;

	/** Some colour is set: the pieces need dynamic material instances. */
	bool HasColors() const { return bBaseColor || bAccentColor || bEmissiveColor; }

	/** The set colours into Instance's parameters (ULevelThemeSettings); the others stay the material's own. */
	void ApplyTo(UMaterialInstanceDynamic& Instance) const;
};
