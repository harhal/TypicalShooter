#include "UI/CharacterSheet/CharacterStats_Presenter.h"

#include "UI/CharacterSheet/CharacterStats_View.h"

void UCharacterStats_Presenter::SetModel(UObject* InModel)
{
	Unbind();
	Model = TWeakInterfacePtr<ICharacterStats_Model>(InModel);
	if (Model.IsValid())
	{
		ChangedHandle = Model->GetCharacterSheetChangedDelegate().AddUObject(this, &UCharacterStats_Presenter::Refresh);
	}
	Refresh();
}

void UCharacterStats_Presenter::SetView(const TSharedPtr<ICharacterStats_View>& InView)
{
	View = InView;
	Refresh();
}

void UCharacterStats_Presenter::BeginDestroy()
{
	Unbind();
	Super::BeginDestroy();
}

void UCharacterStats_Presenter::Unbind()
{
	if (Model.IsValid())
	{
		Model->GetCharacterSheetChangedDelegate().Remove(ChangedHandle);
	}
	Model.Reset();
	ChangedHandle.Reset();
}

void UCharacterStats_Presenter::Refresh() const
{
	if (const TSharedPtr<ICharacterStats_View> PinnedView = View.Pin())
	{
		PinnedView->SetCharacterSheet(Model.IsValid() ? Model->GetCharacterSheet() : FCharacterSheet());
	}
}
