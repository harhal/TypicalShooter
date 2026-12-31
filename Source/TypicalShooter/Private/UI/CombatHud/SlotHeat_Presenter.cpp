#include "UI/CombatHud/SlotHeat_Presenter.h"

#include "UI/CombatHud/SlotHeat_View.h"

void USlotHeat_Presenter::SetModel(UObject* InModel)
{
	Unbind();
	Model = TWeakInterfacePtr<ISlotHeat_Model>(InModel);
	if (Model.IsValid())
	{
		ChangedHandle = Model->GetHudSlotHeatChangedDelegate().AddUObject(this, &USlotHeat_Presenter::Refresh);
	}
	Refresh();
}

void USlotHeat_Presenter::SetView(const TSharedPtr<ISlotHeat_View>& InView)
{
	View = InView;
	Refresh();
}

void USlotHeat_Presenter::BeginDestroy()
{
	Unbind();
	Super::BeginDestroy();
}

void USlotHeat_Presenter::Unbind()
{
	if (Model.IsValid())
	{
		Model->GetHudSlotHeatChangedDelegate().Remove(ChangedHandle);
	}
	Model.Reset();
	ChangedHandle.Reset();
}

void USlotHeat_Presenter::Refresh() const
{
	if (const TSharedPtr<ISlotHeat_View> PinnedView = View.Pin())
	{
		PinnedView->SetHeats(Model.IsValid() ? Model->GetHudSlotHeats() : TArray<FHudSlotHeat>());
	}
}
