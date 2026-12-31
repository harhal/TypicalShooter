// "New item" of the content browser (ItemUpgrades R33): asks for a preset and makes an item with its data.

#pragma once

#include "CoreMinimal.h"
#include "Factories/Factory.h"
#include "ItemDefinitionFactory.generated.h"

class UItemDefinition;

UCLASS()
class TYPICALSHOOTEREDITOR_API UItemDefinitionFactory : public UFactory
{
	GENERATED_BODY()

public:
	UItemDefinitionFactory();

	/** The item to copy; its name, description and icon stay empty for the new one's own. None = an empty item. */
	void SetPreset(const UItemDefinition* InPreset) { Preset = InPreset; }

	// UFactory
	virtual bool ConfigureProperties() override;
	virtual UObject* FactoryCreateNew(UClass* Class, UObject* Parent, FName Name, EObjectFlags Flags, UObject* Context, FFeedbackContext* Warn) override;
	virtual FString GetDefaultNewAssetName() const override;

private:
	UPROPERTY()
	TObjectPtr<const UItemDefinition> Preset;
};
