// Rules all service robots share (ServiceRobots R8): Project Settings -> Game -> Service Robots.

#pragma once

#include "Engine/DeveloperSettings.h"
#include "ServiceRobotSettings.generated.h"

class AEnemyCharacter;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Service Robots"))
class TYPICALSHOOTER_API UServiceRobotSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	/** The guards: as long as one of them knows of a player the service robots attack as well. */
	UPROPERTY(Config, EditAnywhere, Category = "Alert")
	TArray<TSoftClassPtr<AEnemyCharacter>> Guards;

	bool IsGuard(const AEnemyCharacter& Enemy) const;
};
