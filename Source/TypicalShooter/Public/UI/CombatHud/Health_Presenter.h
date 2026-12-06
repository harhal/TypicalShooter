// Combat HUD, health counter (MVP): keeps an IHealth_View in sync with an IHealth_Model - pushes the health when the
// model or the view is set and on every change of the model.

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/Health_Model.h"
#include "UObject/Object.h"
#include "UObject/WeakInterfacePtr.h"
#include "Health_Presenter.generated.h"

class IHealth_View;

UCLASS()
class TYPICALSHOOTER_API UHealth_Presenter : public UObject
{
	GENERATED_BODY()

public:
	/** InModel may be null (no pawn / no health): the view shows nothing. */
	void SetModel(UObject* InModel);
	void SetView(const TSharedPtr<IHealth_View>& InView);

	virtual void BeginDestroy() override;

private:
	void Unbind();
	void Refresh() const;

	TWeakInterfacePtr<IHealth_Model> Model;
	TWeakPtr<IHealth_View> View;
	FDelegateHandle ChangedHandle;
};
