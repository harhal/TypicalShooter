// Inventory screen, character stats (MVP): keeps an ICharacterStats_View in sync with an ICharacterStats_Model.

#pragma once

#include "CoreMinimal.h"
#include "UI/CharacterSheet/CharacterStats_Model.h"
#include "UObject/Object.h"
#include "UObject/WeakInterfacePtr.h"
#include "CharacterStats_Presenter.generated.h"

class ICharacterStats_View;

UCLASS()
class TYPICALSHOOTER_API UCharacterStats_Presenter : public UObject
{
	GENERATED_BODY()

public:
	/** InModel may be null (no pawn): the view shows an empty sheet. */
	void SetModel(UObject* InModel);
	void SetView(const TSharedPtr<ICharacterStats_View>& InView);

	virtual void BeginDestroy() override;

private:
	void Unbind();
	void Refresh() const;

	TWeakInterfacePtr<ICharacterStats_Model> Model;
	TWeakPtr<ICharacterStats_View> View;
	FDelegateHandle ChangedHandle;
};
