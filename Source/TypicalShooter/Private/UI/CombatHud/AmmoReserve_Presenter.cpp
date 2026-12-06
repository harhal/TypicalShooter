#include "UI/CombatHud/AmmoReserve_Presenter.h"

#include "UI/CombatHud/AmmoReserve_View.h"

void UAmmoReserve_Presenter::SetModel(UObject* InModel)
{
	Unbind();
	Model = TWeakInterfacePtr<IAmmoReserve_Model>(InModel);
	if (Model.IsValid())
	{
		ChangedHandle = Model->GetHudAmmoReserveChangedDelegate().AddUObject(this, &UAmmoReserve_Presenter::Refresh);
	}
	Refresh();
}

void UAmmoReserve_Presenter::SetView(const TSharedPtr<IAmmoReserve_View>& InView)
{
	View = InView;
	Refresh();
}

void UAmmoReserve_Presenter::BeginDestroy()
{
	Unbind();
	Super::BeginDestroy();
}

void UAmmoReserve_Presenter::Unbind()
{
	if (Model.IsValid())
	{
		Model->GetHudAmmoReserveChangedDelegate().Remove(ChangedHandle);
	}
	Model.Reset();
	ChangedHandle.Reset();
}

void UAmmoReserve_Presenter::Refresh() const
{
	if (const TSharedPtr<IAmmoReserve_View> PinnedView = View.Pin())
	{
		PinnedView->SetReserves(Model.IsValid() ? Model->GetHudAmmoReserves() : TArray<FHudAmmoReserve>());
	}
}
