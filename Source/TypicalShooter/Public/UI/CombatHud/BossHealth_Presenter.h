// Combat HUD, boss health bar (MVP): keeps an IBossHealth_View in sync with an IBossHealth_Model - pushes when the model or the view is
// set and on every change of the model.

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/BossHealth_Model.h"
#include "UObject/Object.h"
#include "UObject/WeakInterfacePtr.h"
#include "BossHealth_Presenter.generated.h"

class IBossHealth_View;

UCLASS()
class TYPICALSHOOTER_API UBossHealth_Presenter : public UObject
{
	GENERATED_BODY()

public:
	/** InModel may be null (no world): the view shows nothing. */
	void SetModel(UObject* InModel);
	void SetView(const TSharedPtr<IBossHealth_View>& InView);

	virtual void BeginDestroy() override;

private:
	void Unbind();
	void Refresh() const;

	TWeakInterfacePtr<IBossHealth_Model> Model;
	TWeakPtr<IBossHealth_View> View;
	FDelegateHandle ChangedHandle;
};
