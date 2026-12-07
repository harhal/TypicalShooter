// Combat HUD, power sources (MVP): keeps an IPowerSources_View in sync with an IPowerSources_Model - pushes the sources
// when the model or the view is set and on every change of the model.

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/PowerSources_Model.h"
#include "UObject/Object.h"
#include "UObject/WeakInterfacePtr.h"
#include "PowerSources_Presenter.generated.h"

class IPowerSources_View;

UCLASS()
class TYPICALSHOOTER_API UPowerSources_Presenter : public UObject
{
	GENERATED_BODY()

public:
	/** InModel may be null (no pawn): no sources. */
	void SetModel(UObject* InModel);
	void SetView(const TSharedPtr<IPowerSources_View>& InView);

	virtual void BeginDestroy() override;

private:
	void Unbind();
	void Refresh() const;

	TWeakInterfacePtr<IPowerSources_Model> Model;
	TWeakPtr<IPowerSources_View> View;
	FDelegateHandle ChangedHandle;
};
