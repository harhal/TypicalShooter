#include "Enemies/Types/EnemyExplosion.h"

#include "Shooting/ShootingTags.h"
#include "Shooting/ShotExplosion.h"

void EnemyExplosion::Explode(UWorld& World, const FVector& Center, const float Radius, const float Damage, AActor* Source, const float EdgeShare, const FHitPush& Push)
{
	FShotExplosion Explosion;
	Explosion.Radius = Radius;
	Explosion.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Damage);
	Explosion.Damage.Instigator = Source;
	Explosion.Push = Push;
	FRadialDamageExplosion Radial;
	Radial.EdgeDamageShare = EdgeShare;
	Explosion.Behavior = TInstancedStruct<FExplosionBehavior>::Make<FRadialDamageExplosion>(Radial);
	Explosion.Explode(World, Center, nullptr, Source);
}
