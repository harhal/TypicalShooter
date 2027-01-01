#include "UI/CombatHud/EnemyBars_Presenter.h"

#include "PlayerOptions/PlayerOptions.h"
#include "UI/CombatHud/EnemyBars_View.h"

void UEnemyBars_Presenter::SetModel(UObject* InModel)
{
	Unbind();
	Model = TWeakInterfacePtr<IEnemyBars_Model>(InModel);
	if (Model.IsValid())
	{
		ChangedHandle = Model->GetHudEnemiesChangedDelegate().AddUObject(this, &UEnemyBars_Presenter::Refresh);
		// The view sleeps while the bars are switched off: it has to hear that they are back.
		SwitchedHandle = UPlayerOptions::Get().OnEnemyBarsSwitched.AddUObject(this, &UEnemyBars_Presenter::Refresh);
	}
	Refresh();
}

void UEnemyBars_Presenter::SetView(const TSharedPtr<IEnemyBars_View>& InView)
{
	View = InView;
	Refresh();
}

void UEnemyBars_Presenter::BeginDestroy()
{
	Unbind();
	Super::BeginDestroy();
}

void UEnemyBars_Presenter::Unbind()
{
	if (Model.IsValid())
	{
		Model->GetHudEnemiesChangedDelegate().Remove(ChangedHandle);
	}
	if (SwitchedHandle.IsValid())
	{
		UPlayerOptions::Get().OnEnemyBarsSwitched.Remove(SwitchedHandle);
	}
	Model.Reset();
	ChangedHandle.Reset();
	SwitchedHandle.Reset();
}

void UEnemyBars_Presenter::Refresh() const
{
	if (const TSharedPtr<IEnemyBars_View> PinnedView = View.Pin())
	{
		PinnedView->SetEnemies(Model.IsValid() ? Model->GetHudEnemies() : TArray<FHudEnemy>());
	}
}
