#include "Enemies/EnemyBossBarComponent.h"

#include "Algo/Transform.h"
#include "Enemies/EnemyPhasesComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/DataValidation.h"
#include "Shooting/HealthComponent.h"
#include "UI/CombatHud/BossStatusSubsystem.h"

UEnemyBossBarComponent::UEnemyBossBarComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UEnemyBossBarComponent::BeginPlay()
{
	Super::BeginPlay();
	GetOwner()->bAlwaysRelevant = true;
	if (UHealthComponent* Health = GetOwner()->FindComponentByClass<UHealthComponent>())
	{
		Health->GetHudHealthChangedDelegate().AddUObject(this, &UEnemyBossBarComponent::Report);
	}
	if (IStun_Model* Stun = Cast<IStun_Model>(GetOwner()->FindComponentByInterface(UStun_Model::StaticClass())))
	{
		Stun->GetHudStunChangedDelegate().AddUObject(this, &UEnemyBossBarComponent::Report);
	}
	if (UEnemyPhasesComponent* Phases = GetOwner()->FindComponentByClass<UEnemyPhasesComponent>())
	{
		Phases->GetChangedDelegate().AddWeakLambda(this, [this](int32, bool) { Report(); });
	}
	Report();
}

void UEnemyBossBarComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UBossStatusSubsystem* Status = UWorld::GetSubsystem<UBossStatusSubsystem>(GetWorld()))
	{
		Status->Forget(*GetOwner());
	}
	Super::EndPlay(EndPlayReason);
}

void UEnemyBossBarComponent::Report() const
{
	UBossStatusSubsystem* Status = UWorld::GetSubsystem<UBossStatusSubsystem>(GetWorld());
	const UHealthComponent* Health = GetOwner()->FindComponentByClass<UHealthComponent>();
	if (!Status || !Health)
	{
		return;
	}
	FHudBoss Boss;
	Boss.Name = Name;
	Boss.Health = Health->GetHudHealth();
	if (const IStun_Model* Stun = Cast<IStun_Model>(GetOwner()->FindComponentByInterface(UStun_Model::StaticClass())))
	{
		Boss.Stun = Stun->GetHudStun();
	}
	if (const UEnemyPhasesComponent* Phases = GetOwner()->FindComponentByClass<UEnemyPhasesComponent>())
	{
		Algo::Transform(Phases->Later, Boss.PhaseMarks, &FEnemyPhase::HealthShare);
		Boss.PhasesBegun = Phases->GetPhase();
	}
	Status->Report(*GetOwner(), Boss);
}

#if WITH_EDITOR
EDataValidationResult UEnemyBossBarComponent::IsDataValid(FDataValidationContext& Context) const
{
	if (Name.IsEmpty())
	{
		Context.AddError(INVTEXT("The boss's health bar has no name: Boss Bar -> Name."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
