// Combat HUD, grenade / shield bars (MVP): keeps an IReceiverSlots_View in sync with an IReceiverSlots_Model - pushes
// the grenade and shield slots when the model or the view is set and on every change of the model.

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/ReceiverSlots_Model.h"
#include "UObject/Object.h"
#include "UObject/WeakInterfacePtr.h"
#include "ReceiverSlots_Presenter.generated.h"

class IReceiverSlots_View;

UCLASS()
class TYPICALSHOOTER_API UReceiverSlots_Presenter : public UObject
{
	GENERATED_BODY()

public:
	/** Slots the HUD shows, in order. */
	static TConstArrayView<EReceiverSlot> GetShownSlots();

	/** InModel may be null (no pawn): every slot is hidden. */
	void SetModel(UObject* InModel);
	void SetView(const TSharedPtr<IReceiverSlots_View>& InView);

	virtual void BeginDestroy() override;

private:
	void Unbind();
	void Refresh() const;

	TWeakInterfacePtr<IReceiverSlots_Model> Model;
	TWeakPtr<IReceiverSlots_View> View;
	FDelegateHandle ChangedHandle;
};
