#include "UI/CombatHud/Health_Presenter.h"

#include "UI/CombatHud/Health_View.h"

void UHealth_Presenter::SetModel(UObject* InModel)
{
	Unbind();
	Model = TWeakInterfacePtr<IHealth_Model>(InModel);
	if (Model.IsValid())
	{
		ChangedHandle = Model->GetHudHealthChangedDelegate().AddUObject(this, &UHealth_Presenter::Refresh);
	}
	Refresh();
}

void UHealth_Presenter::SetView(const TSharedPtr<IHealth_View>& InView)
{
	View = InView;
	Refresh();
}

void UHealth_Presenter::BeginDestroy()
{
	Unbind();
	Super::BeginDestroy();
}

void UHealth_Presenter::Unbind()
{
	if (Model.IsValid())
	{
		Model->GetHudHealthChangedDelegate().Remove(ChangedHandle);
	}
	Model.Reset();
	ChangedHandle.Reset();
}

void UHealth_Presenter::Refresh() const
{
	if (const TSharedPtr<IHealth_View> PinnedView = View.Pin())
	{
		PinnedView->SetHealth(Model.IsValid() ? Model->GetHudHealth() : FHudHealth());
	}
}
