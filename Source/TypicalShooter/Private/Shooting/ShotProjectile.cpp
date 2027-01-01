#include "Shooting/ShotProjectile.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "Misc/DataValidation.h"
#include "Net/UnrealNetwork.h"
#include "Shooting/HitMarkerComponent.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotBlocker.h"
#include "Shooting/ShotCollision.h"
#include "Shooting/ShotDamageReceiver.h"
#include "Shooting/ShotProjectileMovementComponent.h"

AShotProjectile::AShotProjectile()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;
	bReplicates = true;
	SetReplicatingMovement(true);

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	ShotCollision::Apply(*Collision);
	RootComponent = Collision;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Collision);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Movement = CreateDefaultSubobject<UShotProjectileMovementComponent>(TEXT("Movement"));
	Movement->SetUpdatedComponent(Collision);
	Movement->bRotationFollowsVelocity = true;
	Movement->bShouldBounce = false;
}

AShotProjectile* AShotProjectile::SpawnShot(UWorld* World, const TSubclassOf<AShotProjectile> Class,
	const FTransform& SpawnTransform, const FProjectileShotParams& Params, AActor* Owner, APawn* Instigator)
{
	if (!World || !Class)
	{
		return nullptr;
	}
	AShotProjectile* Projectile = World->SpawnActorDeferred<AShotProjectile>(Class, SpawnTransform, Owner, Instigator,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Projectile)
	{
		return nullptr;
	}
	Projectile->Params = Params;
	Projectile->Params.DamageLossPerHit = FMath::Clamp(Params.DamageLossPerHit, 0.f, 1.f);
	if (!Projectile->Params.Damage.Instigator.IsValid())
	{
		Projectile->Params.Damage.Instigator = Instigator ? Instigator : Owner;
	}
	if (!Projectile->Params.Explosion.Damage.Instigator.IsValid())
	{
		Projectile->Params.Explosion.Damage.Instigator = Projectile->Params.Damage.Instigator;
	}
	if (const FCurseBehavior* Curse = Params.Curse.GetPtr<FCurseBehavior>(); Curse && Curse->IsSticky())
	{
		Projectile->Params.Damage.Tags.AddTag(ShootingTags::Damage_Trait_Sticky);
	}
	Projectile->Flight = FVector2D(Params.Speed, Params.GravityScale);
	Projectile->IgnoredActor = Params.Ignored;
	Projectile->ApplyParams(); // before FinishSpawning: the movement component turns InitialSpeed into velocity there
	Projectile->FinishSpawning(SpawnTransform);
	return Projectile;
}

bool AShotProjectile::HandleShotHit(const FHitResult& Hit)
{
	if (IShotBlocker* Blocker = Cast<IShotBlocker>(Hit.GetComponent()); Blocker && Blocker->BlocksShots())
	{
		if (HasAuthority())
		{
			Blocker->NotifyShotBlocked(Hit.ImpactPoint);
			TellHit(Hit, nullptr);
			ExplodeAt(Hit.Location, Hit.ImpactNormal, nullptr);
		}
		return false;
	}
	if (IShotDamageReceiver* Receiver = IShotDamageReceiver::FindOnActor(Hit.GetActor()); Receiver && Receiver->IsProtected())
	{
		if (HasAuthority())
		{
			Receiver->ReceiveShotDamage(Params.Damage, Hit);
			TellHit(Hit, nullptr);
			ExplodeAt(Hit.Location, Hit.ImpactNormal, nullptr);
		}
		return false;
	}
	if (HasAuthority())
	{
		DealHit(Hit);
	}
	Params.Damage.Scale(1.f - Params.DamageLossPerHit);
	Params.Push.Scale(1.f - Params.DamageLossPerHit);
	// A sticky shot stops in its first hit (R22).
	return Params.Damage.HasTrait(ShootingTags::Damage_Trait_Piercing) && !Params.Damage.HasTrait(ShootingTags::Damage_Trait_Sticky)
		&& Params.DamageLossPerHit < 1.f && Params.Damage.HasDamage();
}

void AShotProjectile::DealHit(const FHitResult& Hit)
{
	UEnemyWeakSpotComponent* Spot = FindWeakSpot(Hit);
	AActor* Target = IShotDamageReceiver::FindOnActor(Hit.GetActor()) ? Hit.GetActor() : nullptr;
	bool bKilled = false;
	if (Target)
	{
		bHitTarget = true;
		// A weak spot on the path multiplies the damage (enemy tactics R24).
		bKilled = IShotDamageReceiver::DealDamage(Target, Spot ? EnemyWeakSpots::ScaleForZone(Params.Damage, Spot->GetMultiplier()) : Params.Damage, Hit);
		// The shooter's hit marker (enemy tactics R26).
		if (UHitMarkerComponent* Markers = UHitMarkerComponent::FindFor(Params.Damage.Instigator.Get()))
		{
			Markers->Report({ Spot != nullptr, Params.bCrit });
		}
	}
	if (Spot)
	{
		Spot->NotifyHit(Spot->GetComponentLocation());
	}
	if (Hit.GetActor())
	{
		Params.Push.ApplyTo(*Hit.GetActor(), GetVelocity());
	}
	if (const FCurseBehavior* Curse = Params.Curse.GetPtr<FCurseBehavior>(); Curse && Hit.GetActor())
	{
		// Away from the shooter (R21); the flight direction if the shooter is gone.
		const AActor* Shooter = Params.Damage.Instigator.Get();
		const FVector Away = Shooter ? Hit.GetActor()->GetActorLocation() - Shooter->GetActorLocation() : GetVelocity();
		Curse->OnProjectileHit({ Hit.GetActor(), Away.GetSafeNormal(), Params.Damage.Instigator.Get() });
	}
	TellHit(Hit, Target);
	if (bKilled)
	{
		TellKill(*Target, GetVelocity().GetSafeNormal(), Params.Damage.GetTotal());
	}
	ExplodeAt(Hit.Location, Hit.ImpactNormal, Target);
}

void AShotProjectile::TellHit(const FHitResult& Hit, AActor* Target) const
{
	FShotEvent Event = MakeEvent(EShotEvent::Hit, Hit.Location);
	Event.Normal = Hit.ImpactNormal;
	Event.Target = Target;
	EventDelegate.Broadcast(Event);
}

FShotEvent AShotProjectile::MakeEvent(const EShotEvent Kind, const FVector& Location) const
{
	FShotEvent Event;
	Event.Kind = Kind;
	Event.Location = Location;
	Event.Direction = GetVelocity().GetSafeNormal();
	Event.Damage = Params.Damage.GetTotal();
	return Event;
}

void AShotProjectile::TellKill(AActor& Killed, const FVector& Direction, const float Damage) const
{
	FShotEvent Event = MakeEvent(EShotEvent::Kill, Killed.GetActorLocation());
	Event.Direction = Direction;
	Event.Target = &Killed;
	Event.Damage = Damage;
	EventDelegate.Broadcast(Event);
}

UEnemyWeakSpotComponent* AShotProjectile::FindWeakSpot(const FHitResult& Hit) const
{
	const AActor* Target = Hit.GetActor();
	return Target ? UEnemyWeakSpotComponent::FindHit(*Target, Hit.TraceStart, Movement->Velocity, Collision->GetScaledSphereRadius(), Hit.GetComponent())
		: nullptr;
}

void AShotProjectile::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(AShotProjectile, Flight, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(AShotProjectile, IgnoredActor, COND_InitialOnly);
}

void AShotProjectile::PostNetReceiveVelocity(const FVector& NewVelocity)
{
	Movement->Velocity = NewVelocity;
}

void AShotProjectile::BeginPlay()
{
	Super::BeginPlay();
	Collision->IgnoreActorWhenMoving(GetOwner(), true);
	Collision->IgnoreActorWhenMoving(GetInstigator(), true);
	ApplyIgnored();
	Movement->OnProjectileStop.AddDynamic(this, &AShotProjectile::OnStopped);
	LastLocation = GetActorLocation();
}

void AShotProjectile::ApplyIgnored() const
{
	if (IgnoredActor)
	{
		Collision->IgnoreActorWhenMoving(IgnoredActor, true);
	}
}

void AShotProjectile::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const FVector Location = GetActorLocation();
	TraveledDistance += FVector::Dist(Location, LastLocation);
	LastLocation = Location;
	if (TraveledDistance >= Params.MaxTravelDistance)
	{
		if (HasAuthority() && !bHitTarget)
		{
			EventDelegate.Broadcast(MakeEvent(EShotEvent::Limit, Location));
		}
		Expire();
	}
}

void AShotProjectile::ApplyParams()
{
	Movement->InitialSpeed = Flight.X;
	Movement->MaxSpeed = Flight.X;
	Movement->ProjectileGravityScale = Flight.Y;
}

void AShotProjectile::Expire()
{
	if (HasAuthority())
	{
		Destroy();
	}
	else
	{
		SetActorHiddenInGame(true); // the server destroys the replicated actor
	}
}

void AShotProjectile::OnStopped(const FHitResult& Hit)
{
	if (HasAuthority() && Params.Damage.HasTrait(ShootingTags::Damage_Trait_Sticky) && Hit.GetComponent())
	{
		AttachTo(*Hit.GetComponent()); // stays in what it hit (R22)
		SetLifeSpan(StuckLifetime);
		return;
	}
	Expire();
}

void AShotProjectile::AttachTo(USceneComponent& Parent)
{
	SetActorTickEnabled(false);
	Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AttachToComponent(&Parent, FAttachmentTransformRules::KeepWorldTransform);
}

void AShotProjectile::ExplodeAt(const FVector& Center, const FVector& Normal, AActor* Target)
{
	if (!Params.Explosion.CanExplode())
	{
		return;
	}
	const TArray<AActor*> Killed = Params.Explosion.Explode(*GetWorld(), Center, Params.Curse.GetPtr<FCurseBehavior>(), this);
	FShotEvent Event = MakeEvent(EShotEvent::Explosion, Center);
	Event.Normal = Normal;
	Event.Target = Target;
	Event.Damage = Params.Explosion.Damage.GetTotal();
	EventDelegate.Broadcast(Event);
	for (AActor* Each : Killed)
	{
		TellKill(*Each, (Each->GetActorLocation() - Center).GetSafeNormal(), Event.Damage);
	}
}

void AShotProjectile::OnRep_Flight()
{
	ApplyParams();
}

#if WITH_EDITOR
EDataValidationResult AShotProjectile::IsDataValid(FDataValidationContext& Context) const
{
	if (!Mesh->GetStaticMesh())
	{
		Context.AddError(INVTEXT("The projectile is invisible: Mesh -> Static Mesh."));
	}
	if (StuckLifetime <= 0.f)
	{
		Context.AddError(INVTEXT("A stuck projectile never goes away: Stuck Lifetime."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
