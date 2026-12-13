// ALevelRoomsBuilder: the look of the built level (Run R15-R17) — the theme of a piece (the biome's, blended with an arena
// style's on the arena's), the biome's light tint and the arenas' own lights. Runs on every machine with the pieces.

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "Components/PointLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "EngineUtils.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"

const ULevelArenaStyle* ALevelRoomsBuilder::GetRoomStyle(const int32 Block) const
{
	return RoomStyles.IsValidIndex(Block) ? RoomStyles[Block].Get() : nullptr;
}

const ULevelArenaStyle* ALevelRoomsBuilder::GetPieceStyle(const FLevelRoomPiece& Piece) const
{
	auto StyleAt = [this](const FLevelCell& Cell) -> const ULevelArenaStyle*
	{
		// A tall arena's air walls take its style too.
		const int32 Owner = Layout.GetBlockAt(Cell);
		const int32 Block = Owner != INDEX_NONE ? Owner : Layout.GetAirBlockAt(Cell);
		return GetRoomStyle(Block);
	};
	const ULevelArenaStyle* Style = StyleAt(Piece.Cell);
	const bool bFace = Piece.Kind == ELevelRoomPieceKind::Wall || Piece.Kind == ELevelRoomPieceKind::Doorway;
	return Style || !bFace ? Style : StyleAt(LevelCells::GetNeighbor(Piece.Cell, Piece.Dir));
}

FLevelVisualTheme ALevelRoomsBuilder::GetRoomTheme(const ULevelArenaStyle* Style) const
{
	return LevelRoomStyles::GetTheme(Biome->GetTheme(), Biome->Rooms, Style);
}

FLevelVisualTheme ALevelRoomsBuilder::GetPieceTheme(const FLevelRoomPiece& Piece) const
{
	return GetRoomTheme(GetPieceStyle(Piece));
}

void ALevelRoomsBuilder::ApplyLights()
{
	if (Biome->GetTheme().bLightTint)
	{
		for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
		{
			It->GetLightComponent()->SetLightColor(Biome->GetTheme().LightTint);
		}
	}
	for (int32 Block = 0; Block < RoomStyles.Num(); ++Block)
	{
		const ULevelArenaStyle* Style = RoomStyles[Block];
		const FLevelVisualTheme StyleTheme = Style ? LevelRoomStyles::GetStyleTheme(Biome->Rooms, *Style) : FLevelVisualTheme();
		if (!Style || !StyleTheme.bLightTint || Layout.Blocks[Block].Cells.IsEmpty())
		{
			continue;
		}
		FVector Center = FVector::ZeroVector;
		for (const FLevelCell& Cell : Layout.Blocks[Block].Cells)
		{
			Center += Geometry.GetCellLocation(Cell);
		}
		Center = Center / Layout.Blocks[Block].Cells.Num() + FVector(0.f, 0.f, ArenaLightHeight);
		if (AActor* Light = SpawnPiece(TSoftClassPtr<AActor>(APointLight::StaticClass()), FTransform(Center)))
		{
			UPointLightComponent* Component = CastChecked<UPointLightComponent>(CastChecked<APointLight>(Light)->GetLightComponent());
			Component->SetMobility(EComponentMobility::Movable);
			Component->SetLightColor(StyleTheme.LightTint);
			Component->SetAttenuationRadius(ArenaLightRadius);
		}
	}
}
