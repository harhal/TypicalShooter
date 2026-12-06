// Combat HUD, ammo reserve counter (MVP): keeps an IAmmoReserve_View in sync with an IAmmoReserve_Model - pushes the
// reserves when the model or the view is set and on every change of the model.

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/AmmoReserve_Model.h"
#include "UObject/Object.h"
#include "UObject/WeakInterfacePtr.h"
#include "AmmoReserve_Presenter.generated.h"

class IAmmoReserve_View;

UCLASS()
class TYPICALSHOOTER_API UAmmoReserve_Presenter : public UObject
{
	GENERATED_BODY()

public:
	/** InModel may be null (no pawn / no reserve): the view shows nothing. */
	void SetModel(UObject* InModel);
	void SetView(const TSharedPtr<IAmmoReserve_View>& InView);

	virtual void BeginDestroy() override;

private:
	void Unbind();
	void Refresh() const;

	TWeakInterfacePtr<IAmmoReserve_Model> Model;
	TWeakPtr<IAmmoReserve_View> View;
	FDelegateHandle ChangedHandle;
};
