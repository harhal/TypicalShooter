#include "Enemies/Types/EnemyExplosion.h"

#include "Grenade/GrenadeTypes.h"
#include "Shooting/ShootingTags.h"

void EnemyExplosion::Explode(UWorld& World, const FVector& Center, const float Radius, const float Damage, AActor* Source, const float EdgeShare)
{
	FGrenadeSnapshot Snapshot;
	Snapshot.Radius = Radius;
	Snapshot.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Damage);
	Snapshot.Damage.Instigator = Source;
	FRadialDamageExplosion Radial;
	Radial.EdgeDamageShare = EdgeShare;
	Radial.Explode(FGrenadeExplosionContext{&World, Center, Snapshot, Source});
}
