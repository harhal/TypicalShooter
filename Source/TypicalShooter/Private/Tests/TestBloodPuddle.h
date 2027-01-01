// A puddle of blood without looks: the tests do not depend on the hand-edited BP_BloodPuddle.

#pragma once

#include "Blood/BloodPuddle.h"
#include "TestBloodPuddle.generated.h"

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API ATestBloodPuddle : public ABloodPuddle
{
	GENERATED_BODY()
};
