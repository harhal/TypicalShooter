#include "Push/StunOutlineComponent.h"

#include "ActorStencil.h"
#include "GameFramework/Actor.h"
#include "ServerClock.h"
#include "UI/CombatHud/CombatHudSettings.h"
#include "UI/CombatHud/Stun_Model.h"

UStunOutlineComponent::UStunOutlineComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

IStun_Model* UStunOutlineComponent::FindStun() const
{
	return Cast<IStun_Model>(GetOwner()->FindComponentByInterface(UStun_Model::StaticClass()));
}

void UStunOutlineComponent::BeginPlay()
{
	Super::BeginPlay();
	if (IStun_Model* Stun = FindStun())
	{
		Stun->GetHudStunChangedDelegate().AddUObject(this, &UStunOutlineComponent::Refresh);
		Refresh(); // to who joins later
	}
}

void UStunOutlineComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Refresh();
}

void UStunOutlineComponent::Refresh()
{
	const UCombatHudSettings& Settings = UCombatHudSettings::Get();
	const double Now = ServerClock::Now(GetWorld());
	const FHudStun& Stun = FindStun()->GetHudStun();
	SetComponentTickEnabled(Stun.IsStunned(Now));
	if (const bool bLit = Stun.IsLit(Now, Settings.EnemyBars); bLit != bOutlined)
	{
		bOutlined = bLit;
		ActorStencil::Set(*GetOwner(), bLit ? Settings.StunnedStencil : 0);
	}
}
