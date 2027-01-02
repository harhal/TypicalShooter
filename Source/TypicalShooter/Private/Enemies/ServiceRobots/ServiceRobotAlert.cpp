#include "Enemies/ServiceRobots/ServiceRobotAlert.h"

APawn* ServiceRobotAlert::ChooseFoe(const FFacts& Facts, const float GrudgeTime)
{
	if (Facts.bInStation)
	{
		return nullptr;
	}
	return Facts.Shooter && Facts.SecondsSinceShot < GrudgeTime ? Facts.Shooter : Facts.GuardsTarget;
}
