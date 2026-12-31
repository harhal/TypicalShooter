#include "UI/CombatHud/BossHealth_Presenter.h"

#include "UI/CombatHud/BossHealth_View.h"

void UBossHealth_Presenter::SetModel(UObject* InModel)
{
	Unbind();
	Model = TWeakInterfacePtr<IBossHealth_Model>(InModel);
	if (Model.IsValid())
	{
		ChangedHandle = Model->GetHudBossChangedDelegate().AddUObject(this, &UBossHealth_Presenter::Refresh);
	}
	Refresh();
}

void UBossHealth_Presenter::SetView(const TSharedPtr<IBossHealth_View>& InView)
{
	View = InView;
	Refresh();
}

void UBossHealth_Presenter::BeginDestroy()
{
	Unbind();
	Super::BeginDestroy();
}

void UBossHealth_Presenter::Unbind()
{
	if (Model.IsValid())
	{
		Model->GetHudBossChangedDelegate().Remove(ChangedHandle);
	}
	Model.Reset();
	ChangedHandle.Reset();
}

void UBossHealth_Presenter::Refresh() const
{
	if (const TSharedPtr<IBossHealth_View> PinnedView = View.Pin())
	{
		PinnedView->SetBoss(Model.IsValid() ? Model->GetHudBoss() : FHudBoss());
	}
}
