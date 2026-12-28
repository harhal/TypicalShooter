#include "Grenade/GrenadeTypes.h"

FGrenadeParams::FGrenadeParams()
{
	Explosion = TInstancedStruct<FExplosionBehavior>::Make<FRadialDamageExplosion>();
}
