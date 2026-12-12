// ALevelRoomsBuilder: the look of the built level (Run R15-R17) — the theme of a piece (the biome's, blended with an arena
// style's on the arena's), the biome's light tint and the arenas' own lights. Runs on every machine with the pieces.

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "EngineUtils.h"
#include "Components/PointLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"

const ULevelArenaStyle* ALevelRoomsBuilder::GetPieceArenaStyle(const FLevelRoomPiece& Piece) const
{
	auto StyleAt = [this](const FLevelCell& Cell) -> const ULevelArenaStyle*
	{
		// A tall arena's air walls take its style too.
		const int32 Owner = Layout.GetBlockAt(Cell);
		const int32 Block = Owner != INDEX_NONE ? Owner : Layout.GetAirBlockAt(Cell);
		return ArenaStyles.IsValidIndex(Block) ? ArenaStyles[Block].Get() : nullptr;
	};
	const ULevelArenaStyle* Style = StyleAt(Piece.Cell);
	const bool bFace = Piece.Kind == ELevelRoomPieceKind::Wall || Piece.Kind == ELevelRoomPieceKind::Doorway;
	return Style || !bFace ? Style : StyleAt(LevelCells::GetNeighbor(Piece.Cell, Piece.Dir));
}

FLevelVisualTheme ALevelRoomsBuilder::GetPieceTheme(const FLevelRoomPiece& Piece) const
{
	const ULevelArenaStyle* Style = GetPieceArenaStyle(Piece);
	return Style ? LevelVisualTheme::Blend(Biome->GetTheme(), Style->GetTheme(), Style->BlendWeight) : Biome->GetTheme();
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
	for (int32 Block = 0; Block < ArenaStyles.Num(); ++Block)
	{
		const ULevelArenaStyle* Style = ArenaStyles[Block];
		if (!Style || !Style->GetTheme().bLightTint || Layout.Blocks[Block].Cells.IsEmpty())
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
			Component->SetLightColor(Style->GetTheme().LightTint);
			Component->SetAttenuationRadius(ArenaLightRadius);
		}
	}
}
