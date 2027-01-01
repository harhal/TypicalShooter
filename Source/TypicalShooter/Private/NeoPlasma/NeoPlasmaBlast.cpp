#include "NeoPlasma/NeoPlasmaBlast.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "NeoPlasma/NeoPlasmaPool.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotExplosion.h"

void FNeoPlasmaBlast::Explode(AActor& Holder, const FVector& Center, const float DamageScale, AActor* Source) const
{
	UWorld& World = *Holder.GetWorld();
	FShotExplosion Blast;
	Blast.Radius = Radius;
	Blast.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Damage * DamageScale);
	Blast.Damage.Instigator = Source;
	Blast.Push = Push;
	Blast.Damage.Tags.AddTag(ShootingTags::Damage_Trait_HurtsShooter); // everybody near, who set it off too (R4)
	FRadialDamageExplosion Radial;
	Radial.EdgeDamageShare = EdgeShare;
	Blast.Behavior = TInstancedStruct<FExplosionBehavior>::Make<FRadialDamageExplosion>(Radial);
	Blast.Explode(World, Center, nullptr, &Holder);

	FHitResult Floor;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(NeoPlasmaPool), false, &Holder);
	if (!PoolClass || !World.LineTraceSingleByObjectType(Floor, Center, Center - FVector(0.0, 0.0, FloorProbe), ECC_WorldStatic, Params))
	{
		return;
	}
	const FTransform Place(Floor.ImpactPoint);
	if (AActor* Pool = World.SpawnActorDeferred<AActor>(PoolClass, Place, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
	{
		CastChecked<INeoPlasmaPool>(Pool)->Spill(Source, &Holder);
		Pool->FinishSpawning(Place);
	}
}
