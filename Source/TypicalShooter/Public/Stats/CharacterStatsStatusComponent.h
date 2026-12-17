// Health and character stats of the owner for the inventory screen (ICharacterStats_Model, InventoryUI R-S5): reads the
// ability system's attributes and reports their changes, on the server and on clients.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "UI/CharacterSheet/CharacterStats_Model.h"
#include "CharacterStatsStatusComponent.generated.h"

class UAbilitySystemComponent;
struct FOnAttributeChangeData;

UCLASS(ClassGroup = (Stats), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UCharacterStatsStatusComponent : public UActorComponent, public ICharacterStats_Model
{
	GENERATED_BODY()

public:
	virtual FCharacterSheet GetCharacterSheet() const override;
	virtual FCharacterSheetChangedDelegate& GetCharacterSheetChangedDelegate() override { return ChangedDelegate; }

protected:
	virtual void BeginPlay() override;

private:
	void HandleAttributeChanged(const FOnAttributeChangeData& Data);

	FCharacterSheetChangedDelegate ChangedDelegate;

	UPROPERTY(Transient)
	TObjectPtr<UAbilitySystemComponent> Asc;
};
