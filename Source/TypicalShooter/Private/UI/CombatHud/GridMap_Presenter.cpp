#include "UI/CombatHud/GridMap_Presenter.h"

#include "UI/CombatHud/GridMap_View.h"

void UGridMap_Presenter::SetModel(UObject* InModel)
{
	Unbind();
	Model = TWeakInterfacePtr<IGridMap_Model>(InModel);
	if (Model.IsValid())
	{
		ChangedHandle = Model->GetGridMapChangedDelegate().AddUObject(this, &ThisClass::Refresh);
	}
	Refresh();
}

void UGridMap_Presenter::SetView(const TSharedPtr<IGridMap_View>& InView)
{
	View = InView;
	Refresh();
}

void UGridMap_Presenter::BeginDestroy()
{
	Unbind();
	Super::BeginDestroy();
}

void UGridMap_Presenter::Unbind()
{
	if (Model.IsValid())
	{
		Model->GetGridMapChangedDelegate().Remove(ChangedHandle);
	}
	Model.Reset();
	ChangedHandle.Reset();
}

void UGridMap_Presenter::Refresh() const
{
	if (const TSharedPtr<IGridMap_View> PinnedView = View.Pin())
	{
		PinnedView->SetMap(Model.IsValid() ? Model->GetGridMap() : FGridMap());
	}
}
