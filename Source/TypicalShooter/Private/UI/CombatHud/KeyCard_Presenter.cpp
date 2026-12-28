#include "UI/CombatHud/KeyCard_Presenter.h"

#include "UI/CombatHud/KeyCard_View.h"

void UKeyCard_Presenter::SetModel(UObject* InModel)
{
	Unbind();
	Model = TWeakInterfacePtr<IKeyCard_Model>(InModel);
	if (Model.IsValid())
	{
		ChangedHandle = Model->GetKeyCardChangedDelegate().AddUObject(this, &UKeyCard_Presenter::Refresh);
	}
	Refresh();
}

void UKeyCard_Presenter::SetView(const TSharedPtr<IKeyCard_View>& InView)
{
	View = InView;
	Refresh();
}

void UKeyCard_Presenter::BeginDestroy()
{
	Unbind();
	Super::BeginDestroy();
}

void UKeyCard_Presenter::Unbind()
{
	if (Model.IsValid())
	{
		Model->GetKeyCardChangedDelegate().Remove(ChangedHandle);
	}
	Model.Reset();
	ChangedHandle.Reset();
}

void UKeyCard_Presenter::Refresh() const
{
	if (const TSharedPtr<IKeyCard_View> PinnedView = View.Pin())
	{
		PinnedView->SetHasKeyCard(Model.IsValid() && Model->HasKeyCard());
	}
}
