// Combat HUD, bars over the enemies (MVP): keeps an IEnemyBars_View in sync with an IEnemyBars_Model - pushes when the model or the view is
// set, on every change of the model and when the player switches the bars on or off.

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/EnemyBars_Model.h"
#include "UObject/Object.h"
#include "UObject/WeakInterfacePtr.h"
#include "EnemyBars_Presenter.generated.h"

class IEnemyBars_View;

UCLASS()
class TYPICALSHOOTER_API UEnemyBars_Presenter : public UObject
{
	GENERATED_BODY()

public:
	/** InModel may be null (no world): the view shows nothing. */
	void SetModel(UObject* InModel);
	void SetView(const TSharedPtr<IEnemyBars_View>& InView);

	virtual void BeginDestroy() override;

private:
	void Unbind();
	void Refresh() const;

	TWeakInterfacePtr<IEnemyBars_Model> Model;
	TWeakPtr<IEnemyBars_View> View;
	FDelegateHandle ChangedHandle;
	FDelegateHandle SwitchedHandle;
};
