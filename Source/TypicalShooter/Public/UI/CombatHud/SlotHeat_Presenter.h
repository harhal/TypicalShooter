// Combat HUD, heat bars (MVP): keeps an ISlotHeat_View in sync with an ISlotHeat_Model - pushes the slots when the model or the
// view is set and on every change of the model.

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/SlotHeat_Model.h"
#include "UObject/Object.h"
#include "UObject/WeakInterfacePtr.h"
#include "SlotHeat_Presenter.generated.h"

class ISlotHeat_View;

UCLASS()
class TYPICALSHOOTER_API USlotHeat_Presenter : public UObject
{
	GENERATED_BODY()

public:
	/** InModel may be null (no pawn): no slots. */
	void SetModel(UObject* InModel);
	void SetView(const TSharedPtr<ISlotHeat_View>& InView);

	virtual void BeginDestroy() override;

private:
	void Unbind();
	void Refresh() const;

	TWeakInterfacePtr<ISlotHeat_Model> Model;
	TWeakPtr<ISlotHeat_View> View;
	FDelegateHandle ChangedHandle;
};
