// Combat HUD, key card icon (MVP): keeps an IKeyCard_View in sync with an IKeyCard_Model - pushes when the model or the view is
// set and on every change of the model.

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/KeyCard_Model.h"
#include "UObject/Object.h"
#include "UObject/WeakInterfacePtr.h"
#include "KeyCard_Presenter.generated.h"

class IKeyCard_View;

UCLASS()
class TYPICALSHOOTER_API UKeyCard_Presenter : public UObject
{
	GENERATED_BODY()

public:
	/** InModel may be null (no world): the view shows nothing. */
	void SetModel(UObject* InModel);
	void SetView(const TSharedPtr<IKeyCard_View>& InView);

	virtual void BeginDestroy() override;

private:
	void Unbind();
	void Refresh() const;

	TWeakInterfacePtr<IKeyCard_Model> Model;
	TWeakPtr<IKeyCard_View> View;
	FDelegateHandle ChangedHandle;
};
