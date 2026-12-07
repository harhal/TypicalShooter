#include "UI/CombatHud/ReceiverSlots_Presenter.h"

#include "UI/CombatHud/ReceiverSlots_View.h"

TConstArrayView<EReceiverSlot> UReceiverSlots_Presenter::GetShownSlots()
{
	static const EReceiverSlot Slots[] = { EReceiverSlot::Weapon, EReceiverSlot::Grenade, EReceiverSlot::Shield };
	return Slots;
}

void UReceiverSlots_Presenter::SetModel(UObject* InModel)
{
	Unbind();
	Model = TWeakInterfacePtr<IReceiverSlots_Model>(InModel);
	if (Model.IsValid())
	{
		ChangedHandle = Model->GetHudReceiverSlotsChangedDelegate().AddUObject(this, &UReceiverSlots_Presenter::Refresh);
	}
	Refresh();
}

void UReceiverSlots_Presenter::SetView(const TSharedPtr<IReceiverSlots_View>& InView)
{
	View = InView;
	Refresh();
}

void UReceiverSlots_Presenter::BeginDestroy()
{
	Unbind();
	Super::BeginDestroy();
}

void UReceiverSlots_Presenter::Unbind()
{
	if (Model.IsValid())
	{
		Model->GetHudReceiverSlotsChangedDelegate().Remove(ChangedHandle);
	}
	Model.Reset();
	ChangedHandle.Reset();
}

void UReceiverSlots_Presenter::Refresh() const
{
	if (const TSharedPtr<IReceiverSlots_View> PinnedView = View.Pin())
	{
		for (const EReceiverSlot Slot : GetShownSlots())
		{
			PinnedView->SetSlot(Slot, Model.IsValid() ? Model->GetHudReceiverSlot(Slot) : FReceiverSlotStatus());
		}
	}
}
