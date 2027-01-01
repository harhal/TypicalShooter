#include "Blood/BloodSettings.h"

#include "Blood/BloodRules.h"

const UBloodRules* UBloodSettings::GetRules()
{
	return GetDefault<UBloodSettings>()->Rules.LoadSynchronous();
}
