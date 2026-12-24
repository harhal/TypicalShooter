// A tile actor names its role itself: a class property its blueprints inherit and set (TileActor R2, R5).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/LevelExit.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelElevatorCab.h"
#include "LevelGen/Tiles/LevelTileRole.h"
#include "LevelGen/Tiles/LevelTileActor.h"
#include "UObject/UnrealType.h"

namespace LevelTileActorRoleTest
{
	/** By reflection: the property is what the editor and the asset registry see. */
	FEnumProperty* FindRole()
	{
		return CastField<FEnumProperty>(ALevelTileActor::StaticClass()->FindPropertyByName(TEXT("TileRole")));
	}

	bool HasRole(const UClass* Class, const ELevelTileRole Role)
	{
		const FEnumProperty* Property = FindRole();
		return Property && Class->IsChildOf<ALevelTileActor>()
			&& *Property->ContainerPtrToValuePtr<ELevelTileRole>(Class->GetDefaultObject()) == Role;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTileActorRoleTest, "TypicalShooter.LevelTiles.ActorRole",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FLevelTileActorRoleTest::RunTest(const FString& Parameters)
{
	using namespace LevelTileActorRoleTest;
	const FEnumProperty* Role = FindRole();
	if (!TestNotNull(TEXT("A tile actor has a role"), Role))
	{
		return false;
	}
	TestTrue(TEXT("It is set in the class, not on an instance"), Role->HasAllPropertyFlags(CPF_Edit | CPF_DisableEditOnInstance));
	TestTrue(TEXT("The asset registry knows it without loading the class"), Role->HasAnyPropertyFlags(CPF_AssetRegistrySearchable));
	TestTrue(TEXT("A door is a tile of its role"), HasRole(ALevelDoor::StaticClass(), ELevelTileRole::Door));
	TestTrue(TEXT("An elevator cab is a tile of its role"), HasRole(ALevelElevatorCab::StaticClass(), ELevelTileRole::ElevatorCab));
	TestTrue(TEXT("An exit is a tile of its role"), HasRole(ALevelExit::StaticClass(), ELevelTileRole::Exit));
	return true;
}

#endif
