#include "NeoPlasma/NeoPlasmaBlast.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Grenade/GrenadeTypes.h"
#include "NeoPlasma/NeoPlasmaPool.h"
#include "Shooting/ShootingTags.h"

void FNeoPlasmaBlast::Explode(AActor& Holder, const FVector& Center, const float DamageScale, AActor* Source) const
{
	UWorld& World = *Holder.GetWorld();
	FGrenadeSnapshot Snapshot;
	Snapshot.Radius = Radius;
	Snapshot.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Damage * DamageScale);
	Snapshot.Damage.Instigator = Source;
	FRadialDamageExplosion Radial;
	Radial.EdgeDamageShare = EdgeShare;
	Radial.Explode(FGrenadeExplosionContext{&World, Center, Snapshot, &Holder});

	FHitResult Floor;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(NeoPlasmaPool), false, &Holder);
	if (!PoolClass || !World.LineTraceSingleByObjectType(Floor, Center, Center - FVector(0.0, 0.0, FloorProbe), ECC_WorldStatic, Params))
	{
		return;
	}
	const FTransform Place(Floor.ImpactPoint);
	if (AActor* Pool = World.SpawnActorDeferred<AActor>(PoolClass, Place, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
	{
		CastChecked<INeoPlasmaPool>(Pool)->Spill(DamageScale, Source, &Holder);
		Pool->FinishSpawning(Place);
	}
}
