// Slums content (SlumsBiome R3): M_LevelTheme_Textured — a kit texture projected in world space (the grey pieces are
// stretched cubes, their UVs do not fit), tinted by the theme colours like M_LevelTheme — its instances and the style.

#include "LevelGen/Slums/SlumsContent.h"

#if WITH_EDITOR

#include "LevelGen/LevelGenContentUtils.h"
#include "LevelGen/Tiles/LevelTileStyle.h"
#include "Engine/Texture2D.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionAbs.h"
#include "Materials/MaterialExpressionAdd.h"
#include "Materials/MaterialExpressionComponentMask.h"
#include "Materials/MaterialExpressionConstant3Vector.h"
#include "Materials/MaterialExpressionCrossProduct.h"
#include "Materials/MaterialExpressionDDX.h"
#include "Materials/MaterialExpressionDDY.h"
#include "Materials/MaterialExpressionDivide.h"
#include "Materials/MaterialExpressionDotProduct.h"
#include "Materials/MaterialExpressionLinearInterpolate.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionNormalize.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionTextureSampleParameter2D.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "Materials/MaterialInstanceConstant.h"

namespace SlumsMaterialsImpl
{
	const FName DiffuseParameter(TEXT("Kit.Diffuse"));
	/** World size of one texture repeat, cm. */
	const FName TileSizeParameter(TEXT("Kit.TileSize"));
	const FName AccentShareParameter(TEXT("Theme.AccentShare"));
	const FName ShadeParameter(TEXT("Theme.Shade"));

	template <typename T>
	T* Add(UMaterial& Material)
	{
		T* Expression = NewObject<T>(&Material);
		Expression->Material = &Material;
		Material.GetExpressionCollection().AddExpression(Expression);
		return Expression;
	}

	UMaterialExpression* Scalar(UMaterial& Material, const FName Name, const float Default)
	{
		UMaterialExpressionScalarParameter* Parameter = Add<UMaterialExpressionScalarParameter>(Material);
		Parameter->ParameterName = Name;
		Parameter->DefaultValue = Default;
		return Parameter;
	}

	UMaterialExpression* Color(UMaterial& Material, const FName Name, const FLinearColor& Default)
	{
		UMaterialExpressionVectorParameter* Parameter = Add<UMaterialExpressionVectorParameter>(Material);
		Parameter->ParameterName = Name;
		Parameter->DefaultValue = Default;
		return Parameter;
	}

	UMaterialExpression* Mul(UMaterial& Material, UMaterialExpression* A, UMaterialExpression* B)
	{
		UMaterialExpressionMultiply* Node = Add<UMaterialExpressionMultiply>(Material);
		Node->A.Connect(0, A);
		Node->B.Connect(0, B);
		return Node;
	}

	UMaterialExpression* Sum(UMaterial& Material, UMaterialExpression* A, UMaterialExpression* B)
	{
		UMaterialExpressionAdd* Node = Add<UMaterialExpressionAdd>(Material);
		Node->A.Connect(0, A);
		Node->B.Connect(0, B);
		return Node;
	}

	UMaterialExpression* Mask(UMaterial& Material, UMaterialExpression* Input, const bool R, const bool G, const bool B)
	{
		UMaterialExpressionComponentMask* Node = Add<UMaterialExpressionComponentMask>(Material);
		Node->Input.Connect(0, Input);
		Node->R = R;
		Node->G = G;
		Node->B = B;
		Node->A = false;
		return Node;
	}

	UMaterialExpression* Sample(UMaterial& Material, UMaterialExpression* UV, UTexture* Default)
	{
		UMaterialExpressionTextureSampleParameter2D* Node = Add<UMaterialExpressionTextureSampleParameter2D>(Material);
		Node->ParameterName = DiffuseParameter;
		Node->Texture = Default;
		Node->Coordinates.Connect(0, UV);
		return Node;
	}

	/** The face's own normal from the screen derivatives of the world position: the grey box meshes share vertices
	 * between faces, so their smoothed vertex normals would mix the projections in patches. */
	UMaterialExpression* FlatNormal(UMaterial& Material, UMaterialExpression& World)
	{
		UMaterialExpressionDDX* AlongX = Add<UMaterialExpressionDDX>(Material);
		AlongX->Value.Connect(0, &World);
		UMaterialExpressionDDY* AlongY = Add<UMaterialExpressionDDY>(Material);
		AlongY->Value.Connect(0, &World);
		UMaterialExpressionCrossProduct* Cross = Add<UMaterialExpressionCrossProduct>(Material);
		Cross->A.Connect(0, AlongX);
		Cross->B.Connect(0, AlongY);
		UMaterialExpressionNormalize* Normal = Add<UMaterialExpressionNormalize>(Material);
		Normal->VectorInput.Connect(0, Cross);
		return Normal;
	}

	/** Triplanar diffuse: three projections of World / TileSize, weighted by the normal's components to the 8th power
	 * (hex walls stand at 30 / 60 degrees: a lower power lets the stretched side projection streak them). */
	UMaterialExpression* Triplanar(UMaterial& Material, UTexture* Default)
	{
		UMaterialExpressionDivide* Scaled = Add<UMaterialExpressionDivide>(Material);
		UMaterialExpressionWorldPosition* World = Add<UMaterialExpressionWorldPosition>(Material);
		Scaled->A.Connect(0, World);
		Scaled->B.Connect(0, Scalar(Material, TileSizeParameter, 400.f));
		UMaterialExpressionAbs* Normal = Add<UMaterialExpressionAbs>(Material);
		Normal->Input.Connect(0, FlatNormal(Material, *World));
		UMaterialExpression* Squared = Mul(Material, Normal, Normal);
		UMaterialExpression* Fourth = Mul(Material, Squared, Squared);
		UMaterialExpression* Eighth = Mul(Material, Fourth, Fourth);
		UMaterialExpressionConstant3Vector* One = Add<UMaterialExpressionConstant3Vector>(Material);
		One->Constant = FLinearColor::White;
		UMaterialExpressionDotProduct* Total = Add<UMaterialExpressionDotProduct>(Material);
		Total->A.Connect(0, Eighth);
		Total->B.Connect(0, One);
		UMaterialExpressionDivide* Weights = Add<UMaterialExpressionDivide>(Material);
		Weights->A.Connect(0, Eighth);
		Weights->B.Connect(0, Total);
		UMaterialExpression* X = Mul(Material, Sample(Material, Mask(Material, Scaled, false, true, true), Default), Mask(Material, Weights, true, false, false));
		UMaterialExpression* Y = Mul(Material, Sample(Material, Mask(Material, Scaled, true, false, true), Default), Mask(Material, Weights, false, true, false));
		UMaterialExpression* Z = Mul(Material, Sample(Material, Mask(Material, Scaled, true, true, false), Default), Mask(Material, Weights, false, false, true));
		return Sum(Material, Sum(Material, X, Y), Z);
	}

	/** Texture x lerp(Theme.Base, Theme.Accent, Theme.AccentShare) x Theme.Shade; emissive Theme.Emissive. */
	UMaterial* MakeMaterial(UTexture* Default)
	{
		UMaterial* Material = HudAssetPackages::FindOrCreate<UMaterial>(SlumsContent::AssetPath(TEXT("M_LevelTheme_Textured")));
		Material->PreEditChange(nullptr);
		Material->GetExpressionCollection().Empty();
		UMaterialExpressionLinearInterpolate* Tint = Add<UMaterialExpressionLinearInterpolate>(*Material);
		Tint->A.Connect(0, Color(*Material, FLevelVisualTheme::BaseParameter, FLinearColor::White));
		Tint->B.Connect(0, Color(*Material, FLevelVisualTheme::AccentParameter, FLinearColor::White));
		Tint->Alpha.Connect(0, Scalar(*Material, AccentShareParameter, 0.f));
		UMaterialExpression* Shaded = Mul(*Material, Tint, Scalar(*Material, ShadeParameter, 1.f));
		UMaterialEditorOnlyData* Data = Material->GetEditorOnlyData();
		Data->BaseColor.Connect(0, Mul(*Material, Triplanar(*Material, Default), Shaded));
		Data->Roughness.Connect(0, Scalar(*Material, TEXT("Kit.Roughness"), 0.85f));
		Data->EmissiveColor.Connect(0, Color(*Material, FLevelVisualTheme::EmissiveParameter, FLinearColor::Black));
		Material->PostEditChange();
		HudAssetPackages::Save(*Material);
		return Material;
	}

	UTexture2D* LoadTexture(const TCHAR* Name)
	{
		const FString Path = FString::Printf(TEXT("%s/%s.%s"), SlumsContent::KitTextures, Name, Name);
		return LoadObject<UTexture2D>(nullptr, *Path);
	}

	UMaterialInterface* MakeInstance(UMaterial& Parent, const TCHAR* Name, const TCHAR* Texture, const float TileSize)
	{
		UMaterialInstanceConstant* Instance = HudAssetPackages::FindOrCreate<UMaterialInstanceConstant>(SlumsContent::AssetPath(FString(TEXT("MI_Slums_")) + Name));
		Instance->PreEditChange(nullptr);
		Instance->SetParentEditorOnly(&Parent);
		Instance->ClearParameterValuesEditorOnly();
		Instance->SetTextureParameterValueEditorOnly(FMaterialParameterInfo(DiffuseParameter), LoadTexture(Texture));
		Instance->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(TileSizeParameter), TileSize);
		Instance->PostEditChange();
		HudAssetPackages::Save(*Instance);
		return Instance;
	}
}

FString SlumsContent::AssetPath(const FString& Name)
{
	return FString::Printf(TEXT("%s/%s"), Folder, *Name);
}

TSoftObjectPtr<UStaticMesh> SlumsContent::Mesh(const TCHAR* Name)
{
	return TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(FString::Printf(TEXT("%s/SM_%s.SM_%s"), KitMeshes, Name, Name)));
}

FLevelKitPart SlumsContent::Part(const TCHAR* Name, const FVector& Location, const double Yaw, const FVector& Scale, const bool bCollision)
{
	FLevelKitPart Part;
	Part.Mesh = Mesh(Name);
	Part.Transform = FTransform(FRotator(0.0, Yaw, 0.0), Location, Scale);
	Part.bCollision = bCollision;
	return Part;
}

SlumsContent::FMaterials SlumsContent::MakeMaterials()
{
	using namespace SlumsMaterialsImpl;
	UMaterial* Material = MakeMaterial(LoadTexture(TEXT("T_BrokenRoadTile_BaseColor")));
	FMaterials Materials;
	Materials.Street = MakeInstance(*Material, TEXT("Street"), TEXT("T_BrokenRoadTile_BaseColor"), 400.f);
	Materials.Tiles = MakeInstance(*Material, TEXT("Tiles"), TEXT("T_TileFloor01_BaseColor"), 450.f);
	Materials.Pattern = MakeInstance(*Material, TEXT("Pattern"), TEXT("T_TileFloor02_BaseColor"), 224.f);
	Materials.Plaster = MakeInstance(*Material, TEXT("Plaster"), TEXT("T_Wall01_BaseColor"), 600.f);
	Materials.Concrete = MakeInstance(*Material, TEXT("Concrete"), TEXT("T_ElevatorWall_BaseColor"), 400.f);
	return Materials;
}

ULevelTileStyle* SlumsContent::MakeStyle(const FMaterials& Materials)
{
	ULevelTileStyle* Style = HudAssetPackages::FindOrCreate<ULevelTileStyle>(AssetPath(TEXT("DA_TileStyle_Slums")));
	FLevelVisualTheme& Theme = Style->Theme;
	Theme = FLevelVisualTheme();
	Theme.FloorMaterial = Materials.Street;
	Theme.RampMaterial = Materials.Concrete;
	Theme.StripeMaterial = Materials.Concrete;
	Theme.WallMaterial = Materials.Plaster;
	Theme.DoorwayMaterial = Materials.Plaster;
	Theme.GrateMaterial = Materials.Concrete;
	Theme.RailingMaterial = Materials.Concrete;
	// Light tints of the kit textures; rusty accent; a warm, dusty sun.
	Theme.bBaseColor = true;
	Theme.BaseColor = FLinearColor(0.95f, 0.9f, 0.85f);
	Theme.bAccentColor = true;
	Theme.AccentColor = FLinearColor(0.85f, 0.45f, 0.2f);
	Theme.bLightTint = true;
	Theme.LightTint = FLinearColor(1.f, 0.85f, 0.65f);
	HudAssetPackages::Save(*Style);
	return Style;
}

#endif
