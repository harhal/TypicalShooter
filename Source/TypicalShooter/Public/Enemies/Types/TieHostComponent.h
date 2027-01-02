// What reaches a worker with a tie parasite on the neck (TieParasite R7): workers do not die of damage, so the parasite puts this
// component on its worker on the server while it sits there, and hears of every hit and push they take.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Push/PushReceiver.h"
#include "Shooting/ShotDamageReceiver.h"
#include "TieHostComponent.generated.h"

class AOfficeWorker;

DECLARE_DELEGATE_OneParam(FTieHostHurt, const FShotDamage&);
DECLARE_DELEGATE_OneParam(FTieHostPushed, const FPush&);

UCLASS()
class TYPICALSHOOTER_API UTieHostComponent : public UActorComponent, public IShotDamageReceiver, public IPushReceiver
{
	GENERATED_BODY()

public:
	static UTieHostComponent& PutOn(AOfficeWorker& Worker);

	FTieHostHurt Hurt;
	FTieHostPushed Pushed;

	/** In the circle the worker takes nothing. */
	virtual bool IsProtected() const override;
	virtual void ReceiveShotDamage(const FShotDamage& Damage, const FHitResult& Hit) override;
	virtual void ReceivePush(const FPush& Push) override;
};
