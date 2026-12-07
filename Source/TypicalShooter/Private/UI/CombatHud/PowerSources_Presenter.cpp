#include "UI/CombatHud/PowerSources_Presenter.h"

#include "UI/CombatHud/PowerSources_View.h"

void UPowerSources_Presenter::SetModel(UObject* InModel)
{
	Unbind();
	Model = TWeakInterfacePtr<IPowerSources_Model>(InModel);
	if (Model.IsValid())
	{
		ChangedHandle = Model->GetHudPowerSourcesChangedDelegate().AddUObject(this, &UPowerSources_Presenter::Refresh);
	}
	Refresh();
}

void UPowerSources_Presenter::SetView(const TSharedPtr<IPowerSources_View>& InView)
{
	View = InView;
	Refresh();
}

void UPowerSources_Presenter::BeginDestroy()
{
	Unbind();
	Super::BeginDestroy();
}

void UPowerSources_Presenter::Unbind()
{
	if (Model.IsValid())
	{
		Model->GetHudPowerSourcesChangedDelegate().Remove(ChangedHandle);
	}
	Model.Reset();
	ChangedHandle.Reset();
}

void UPowerSources_Presenter::Refresh() const
{
	if (const TSharedPtr<IPowerSources_View> PinnedView = View.Pin())
	{
		PinnedView->SetSources(Model.IsValid() ? Model->GetHudPowerSources() : TArray<FPowerSourceStatus>());
	}
}
