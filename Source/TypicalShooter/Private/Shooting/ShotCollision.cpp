#include "Shooting/ShotCollision.h"

#include "Components/PrimitiveComponent.h"

void ShotCollision::Apply(UPrimitiveComponent& Collision)
{
	Collision.SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Ignore); // other projectiles
	Collision.SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	Collision.SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Collision.CanCharacterStepUpOn = ECB_No;
}
