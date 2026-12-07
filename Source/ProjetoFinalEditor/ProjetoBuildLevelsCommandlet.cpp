#include "ProjetoBuildLevelsCommandlet.h"

#include "Actors/BouncePadActor.h"
#include "Actors/CheckpointActor.h"
#include "Actors/CoinActor.h"
#include "Actors/DestructibleCrateActor.h"
#include "Actors/EfeitoMorteActor.h"
#include "Actors/GateActor.h"
#include "Actors/HazardActor.h"
#include "Actors/InimigoActor.h"
#include "Actors/MenuMusicPlayerActor.h"
#include "Actors/MovingPlatformActor.h"
#include "Actors/MusicaFaseActor.h"
#include "Actors/ProjetilActor.h"
#include "Actors/SpriteDepthActor.h"
#include "Actors/SpriteRotationActor.h"
#include "AssetRegistryModule.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/ActorComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/ModelComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Blueprint.h"
#include "Engine/Brush.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/Level.h"
#include "Engine/PointLight.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Factories/TextureFactory.h"
#include "GameFramework/Character.h"
#include "GameFramework/DefaultPhysicsVolume.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionAbs.h"
#include "Materials/MaterialExpressionAppendVector.h"
#include "Materials/MaterialExpressionComponentMask.h"
#include "Materials/MaterialExpressionConstant.h"
#include "Materials/MaterialExpressionConstant3Vector.h"
#include "Materials/MaterialExpressionDivide.h"
#include "Materials/MaterialExpressionLinearInterpolate.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionSubtract.h"
#include "Materials/MaterialExpressionTextureSample.h"
#include "Materials/MaterialExpressionVertexNormalWS.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Model.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"
#include "PaperSprite.h"
#include "PaperSpriteActor.h"
#include "PaperSpriteComponent.h"
#include "Player/RatinhoCharacter.h"
#include "SpriteEditorOnlyTypes.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"

namespace
{
	const FString OverhaulPngDir = TEXT("/Users/leonardonapoles/.gemini/antigravity/brain/885ceafb-1e80-434c-8a5e-c4d955b2b90d/scratch/overhaul_assets");

	struct FLevelAssets
	{
		UStaticMesh* CubeMesh = nullptr;
		UStaticMesh* PlaneMesh = nullptr;

		// World-aligned crisp pixel-art floor & wall materials
		UMaterialInterface* MatVillaGrassCap = nullptr;
		UMaterialInterface* MatVillaDirt = nullptr;
		UMaterialInterface* MatVillaPlat = nullptr;
		UMaterialInterface* MatBurgoCobble = nullptr;
		UMaterialInterface* MatBurgoStone = nullptr;
		UMaterialInterface* MatCastleFloor = nullptr;
		UMaterialInterface* MatCastleStone = nullptr;
		UMaterialInterface* MatCastleGoldPlat = nullptr;
		UMaterialInterface* MatCastleAbyssBack = nullptr;

		// World-aligned aspect-locked pixel-art parallax backdrop materials
		UMaterialInterface* MatMenuSky = nullptr;
		UMaterialInterface* MatMenuFarClouds = nullptr;
		UMaterialInterface* MatMenuFarMtns = nullptr;
		UMaterialInterface* MatMenuMtns = nullptr;
		UMaterialInterface* MatMenuTrees = nullptr;

		UMaterialInterface* MatVillaSkyMtns = nullptr;
		UMaterialInterface* MatVillaForest = nullptr;

		UMaterialInterface* MatBurgoSky = nullptr;
		UMaterialInterface* MatBurgoClouds = nullptr;
		UMaterialInterface* MatBurgoMtns = nullptr;
		UMaterialInterface* MatBurgoForest = nullptr;
		UMaterialInterface* MatBurgoFarBldgs = nullptr;
		UMaterialInterface* MatBurgoTown = nullptr;

		UMaterialInterface* MatCastleInterior = nullptr;

		// Newly imported crisp pixel-art sprites
		UPaperSprite* SprDoorClosed = nullptr;
		UPaperSprite* SprDoorOpened = nullptr;
		UPaperSprite* SprCheckpointBrazier = nullptr;
		UPaperSprite* SprCastleTorchPlinth = nullptr;
		UPaperSprite* SprCastleWallTorch = nullptr;

		UPaperSprite* SprVillaWoodenHouse = nullptr;
		UPaperSprite* SprVillaStrawHouse = nullptr;
		UPaperSprite* SprVillaPlantHouse = nullptr;
		UPaperSprite* SprVillaHouse = nullptr;
		UPaperSprite* SprVillaTreeHouse = nullptr;
		UPaperSprite* SprVillaTree = nullptr;
		UPaperSprite* SprVillaPine = nullptr;
		UPaperSprite* SprVillaCountryTree = nullptr;
		UPaperSprite* SprVillaBush = nullptr;
		UPaperSprite* SprVillaGrassStrip = nullptr;
		UPaperSprite* SprVillaGrassTuftTall = nullptr;
		UPaperSprite* SprVillaGrassTuftShort = nullptr;

		UPaperSprite* SprCastleModStaircase = nullptr;
		UPaperSprite* SprCastleModWindow = nullptr;
		UPaperSprite* SprCastleModGargoyle = nullptr;
		UPaperSprite* SprCastleModCandles = nullptr;
		UPaperSprite* SprCastleModSkullAltar = nullptr;
		UPaperSprite* SprCastleModRuinWall = nullptr;
		UPaperSprite* SprCastleModTorchSconce = nullptr;
		UPaperSprite* SprCastleModJailBars = nullptr;
		UPaperSprite* SprCastleModStoneArch = nullptr;

		UPaperSprite* SprCastlePropDungeonDoor = nullptr;
		UPaperSprite* SprCastlePropSlitWindow = nullptr;
		UPaperSprite* SprCastlePropCryptArch = nullptr;
		UPaperSprite* SprCastlePropMossColumn = nullptr;
		UPaperSprite* SprCastlePropWoodBridge = nullptr;
		UPaperSprite* SprCastlePropGothicPillar = nullptr;

		// Gameplay & Blueprint classes
		UClass* CoinBP = nullptr;
		UClass* EnemyBP = nullptr;
		UClass* GateBP = nullptr;
		UClass* PlayerBP = nullptr;
		UClass* SpriteDepthBP = nullptr;

		UPaperFlipbook* FB_Skeleton = nullptr;
		UPaperFlipbook* FB_Bat = nullptr;
		UPaperFlipbook* FB_Hellhound = nullptr;
		UPaperFlipbook* FB_Ogre = nullptr;
	};

	bool SaveAssetPkg(UObject* Asset)
	{
		if (!Asset) return false;
		UPackage* Pkg = Asset->GetOutermost();
		FString Filename;
		if (!FPackageName::TryConvertLongPackageNameToFilename(Pkg->GetName(), Filename, FPackageName::GetAssetPackageExtension()))
		{
			return false;
		}
		Pkg->MarkPackageDirty();
		FAssetRegistryModule::AssetCreated(Asset);
		return UPackage::SavePackage(Pkg, Asset, RF_Public | RF_Standalone, *Filename, GError, nullptr, false, true, SAVE_NoError);
	}

	UTexture2D* ImportPixelTexture(const FString& AssetName, const FString& PngFilename, bool bWrapX, bool bWrapY)
	{
		const FString PngPath = OverhaulPngDir / PngFilename;
		TArray<uint8> Bytes;
		if (!FFileHelper::LoadFileToArray(Bytes, *PngPath) || Bytes.Num() == 0)
		{
			UE_LOG(LogTemp, Error, TEXT("ProjetoBuildLevels: Missing pixel PNG %s"), *PngPath);
			return nullptr;
		}

		const FString PkgPath = FString::Printf(TEXT("/Game/ASSETS/Overhaul/Textures/%s"), *AssetName);
		UPackage* Pkg = CreatePackage(*PkgPath);
		Pkg->FullyLoad();

		UTextureFactory* Factory = NewObject<UTextureFactory>();
		Factory->AddToRoot();
		Factory->SuppressImportOverwriteDialog();
		Factory->LODGroup = TEXTUREGROUP_Pixels2D;
		Factory->CompressionSettings = TC_EditorIcon;
		Factory->MipGenSettings = TMGS_NoMipmaps;

		const uint8* Ptr = Bytes.GetData();
		UObject* Imported = Factory->FactoryCreateBinary(
			UTexture2D::StaticClass(), Pkg, *AssetName, RF_Public | RF_Standalone, nullptr, TEXT("png"), Ptr, Ptr + Bytes.Num(), GWarn);
		Factory->RemoveFromRoot();

		UTexture2D* Tex = Cast<UTexture2D>(Imported);
		if (!Tex) return nullptr;

		Tex->SRGB = true;
		Tex->Filter = TF_Nearest;
		Tex->MipGenSettings = TMGS_NoMipmaps;
		Tex->LODGroup = TEXTUREGROUP_Pixels2D;
		Tex->CompressionSettings = TC_EditorIcon;
		Tex->NeverStream = true;
		Tex->AddressX = bWrapX ? TA_Wrap : TA_Clamp;
		Tex->AddressY = bWrapY ? TA_Wrap : TA_Clamp;
		Tex->PostEditChange();
		Tex->UpdateResource();
		SaveAssetPkg(Tex);
		return Tex;
	}

	UPaperSprite* CreatePixelSprite(const FString& SpriteName, UTexture2D* Tex, ESpritePivotMode::Type PivotMode = ESpritePivotMode::Bottom_Center)
	{
		if (!Tex) return nullptr;

		const FString PkgPath = FString::Printf(TEXT("/Game/ASSETS/Overhaul/Sprites/%s"), *SpriteName);
		UPackage* Pkg = CreatePackage(*PkgPath);
		Pkg->FullyLoad();

		UPaperSprite* Sprite = FindObject<UPaperSprite>(Pkg, *SpriteName);
		if (!Sprite)
		{
			Sprite = NewObject<UPaperSprite>(Pkg, *SpriteName, RF_Public | RF_Standalone);
		}
		if (!Sprite) return nullptr;

		FSpriteAssetInitParameters InitParams;
		InitParams.SetTextureAndFill(Tex);
		InitParams.SetPixelsPerUnrealUnit(1.0f);
		Sprite->InitializeSprite(InitParams, true);
		Sprite->SetPivotMode(PivotMode, FVector2D::ZeroVector, true);
		Sprite->PostEditChange();
		SaveAssetPkg(Sprite);
		return Sprite;
	}

	UPaperSprite* ImportPixelSprite(const FString& BaseName, const FString& PngFilename, ESpritePivotMode::Type PivotMode = ESpritePivotMode::Bottom_Center)
	{
		UTexture2D* Tex = ImportPixelTexture(TEXT("T_") + BaseName, PngFilename, false, false);
		return CreatePixelSprite(TEXT("S_") + BaseName, Tex, PivotMode);
	}

	// Creates a world-position-mapped, aspect-ratio-locked, seamlessly tiled horizontal pixel-art parallax material!
	// U = WorldY / WorldTileWidth (wraps cleanly along Y)
	// V = (TopZ - WorldZ) / BandHeight (clamps cleanly at top/bottom rows)
	UMaterial* CreateWorldParallaxMaterial(const FString& AssetName, UTexture2D* Tex,
		float BottomZ, float TopZ, bool bMasked, const FLinearColor& Tint = FLinearColor::White)
	{
		if (!Tex) return nullptr;

		const FIntPoint Size = Tex->GetImportedSize();
		const float BandHeight = FMath::Max(100.0f, TopZ - BottomZ);
		const float Aspect = (Size.Y > 0) ? (static_cast<float>(Size.X) / static_cast<float>(Size.Y)) : 1.0f;
		const float WorldTileWidth = BandHeight * Aspect;

		const FString PkgPath = FString::Printf(TEXT("/Game/ASSETS/Overhaul/Materials/%s"), *AssetName);
		UPackage* Pkg = CreatePackage(*PkgPath);
		Pkg->FullyLoad();

		UMaterial* Mat = NewObject<UMaterial>(Pkg, *AssetName, RF_Public | RF_Standalone);
		Mat->SetShadingModel(MSM_Unlit);
		Mat->TwoSided = true;
		Mat->BlendMode = bMasked ? BLEND_Masked : BLEND_Opaque;
		Mat->OpacityMaskClipValue = 0.35f;

		UMaterialExpressionWorldPosition* WorldPos = NewObject<UMaterialExpressionWorldPosition>(Mat);
		Mat->Expressions.Add(WorldPos);

		UMaterialExpressionComponentMask* MaskY = NewObject<UMaterialExpressionComponentMask>(Mat);
		MaskY->R = 0; MaskY->G = 1; MaskY->B = 0; MaskY->A = 0;
		MaskY->Input.Expression = WorldPos;
		Mat->Expressions.Add(MaskY);

		UMaterialExpressionConstant* ConstTileW = NewObject<UMaterialExpressionConstant>(Mat);
		ConstTileW->R = WorldTileWidth;
		Mat->Expressions.Add(ConstTileW);

		UMaterialExpressionDivide* DivU = NewObject<UMaterialExpressionDivide>(Mat);
		DivU->A.Expression = MaskY;
		DivU->B.Expression = ConstTileW;
		Mat->Expressions.Add(DivU);

		UMaterialExpressionComponentMask* MaskZ = NewObject<UMaterialExpressionComponentMask>(Mat);
		MaskZ->R = 0; MaskZ->G = 0; MaskZ->B = 1; MaskZ->A = 0;
		MaskZ->Input.Expression = WorldPos;
		Mat->Expressions.Add(MaskZ);

		UMaterialExpressionConstant* ConstTopZ = NewObject<UMaterialExpressionConstant>(Mat);
		ConstTopZ->R = TopZ;
		Mat->Expressions.Add(ConstTopZ);

		UMaterialExpressionSubtract* SubTopZ = NewObject<UMaterialExpressionSubtract>(Mat);
		SubTopZ->A.Expression = ConstTopZ;
		SubTopZ->B.Expression = MaskZ;
		Mat->Expressions.Add(SubTopZ);

		UMaterialExpressionConstant* ConstBandH = NewObject<UMaterialExpressionConstant>(Mat);
		ConstBandH->R = BandHeight;
		Mat->Expressions.Add(ConstBandH);

		UMaterialExpressionDivide* DivV = NewObject<UMaterialExpressionDivide>(Mat);
		DivV->A.Expression = SubTopZ;
		DivV->B.Expression = ConstBandH;
		Mat->Expressions.Add(DivV);

		UMaterialExpressionAppendVector* AppendUV = NewObject<UMaterialExpressionAppendVector>(Mat);
		AppendUV->A.Expression = DivU;
		AppendUV->B.Expression = DivV;
		Mat->Expressions.Add(AppendUV);

		UMaterialExpressionTextureSample* Sample = NewObject<UMaterialExpressionTextureSample>(Mat);
		Sample->Texture = Tex;
		Sample->SamplerType = SAMPLERTYPE_Color;
		Sample->Coordinates.Expression = AppendUV;
		Mat->Expressions.Add(Sample);

		UMaterialExpressionConstant3Vector* TintConst = NewObject<UMaterialExpressionConstant3Vector>(Mat);
		TintConst->Constant = Tint;
		Mat->Expressions.Add(TintConst);

		UMaterialExpressionMultiply* MulTint = NewObject<UMaterialExpressionMultiply>(Mat);
		MulTint->A.Expression = Sample;
		MulTint->A.Mask = 1; MulTint->A.MaskR = 1; MulTint->A.MaskG = 1; MulTint->A.MaskB = 1; MulTint->A.MaskA = 0;
		MulTint->B.Expression = TintConst;
		Mat->Expressions.Add(MulTint);

		Mat->EmissiveColor.Expression = MulTint;

		if (bMasked)
		{
			Mat->OpacityMask.Expression = Sample;
			Mat->OpacityMask.Mask = 1;
			Mat->OpacityMask.MaskR = 0;
			Mat->OpacityMask.MaskG = 0;
			Mat->OpacityMask.MaskB = 0;
			Mat->OpacityMask.MaskA = 1;
		}

		Mat->PreEditChange(nullptr);
		Mat->PostEditChange();
		SaveAssetPkg(Mat);
		return Mat;
	}

	UMaterial* CreateSolidUnlitMaterial(const FString& AssetName, const FLinearColor& Color)
	{
		const FString PkgPath = FString::Printf(TEXT("/Game/ASSETS/Overhaul/Materials/%s"), *AssetName);
		UPackage* Pkg = CreatePackage(*PkgPath);
		Pkg->FullyLoad();

		UMaterial* Mat = NewObject<UMaterial>(Pkg, *AssetName, RF_Public | RF_Standalone);
		Mat->SetShadingModel(MSM_Unlit);
		Mat->TwoSided = true;
		Mat->BlendMode = BLEND_Opaque;

		UMaterialExpressionConstant3Vector* ColorConst = NewObject<UMaterialExpressionConstant3Vector>(Mat);
		ColorConst->Constant = Color;
		Mat->Expressions.Add(ColorConst);
		Mat->EmissiveColor.Expression = ColorConst;

		Mat->PreEditChange(nullptr);
		Mat->PostEditChange();
		SaveAssetPkg(Mat);
		return Mat;
	}

	// Creates a zero-stretch world-aligned matte pixel-art floor/wall material!
	// Uses WorldXY for horizontal top faces and World(Y, -Z) for camera-facing vertical faces.
	UMaterial* CreateWorldPixelFloorMaterial(const FString& AssetName, UTexture2D* TopTex, UTexture2D* SideTex,
		float TileSizeCm, const FLinearColor& TopTint = FLinearColor::White, const FLinearColor& SideTint = FLinearColor::White)
	{
		if (!TopTex || !SideTex) return nullptr;

		const FString PkgPath = FString::Printf(TEXT("/Game/ASSETS/Overhaul/Materials/%s"), *AssetName);
		UPackage* Pkg = CreatePackage(*PkgPath);
		Pkg->FullyLoad();

		UMaterial* Mat = NewObject<UMaterial>(Pkg, *AssetName, RF_Public | RF_Standalone);
		Mat->SetShadingModel(MSM_DefaultLit);
		Mat->BlendMode = BLEND_Opaque;

		UMaterialExpressionWorldPosition* WorldPos = NewObject<UMaterialExpressionWorldPosition>(Mat);
		Mat->Expressions.Add(WorldPos);

		UMaterialExpressionConstant* ConstTile = NewObject<UMaterialExpressionConstant>(Mat);
		ConstTile->R = FMath::Max(8.0f, TileSizeCm);
		Mat->Expressions.Add(ConstTile);

		// Top UV = WorldPos.XY / TileSize
		UMaterialExpressionComponentMask* MaskXY = NewObject<UMaterialExpressionComponentMask>(Mat);
		MaskXY->R = 1; MaskXY->G = 1; MaskXY->B = 0; MaskXY->A = 0;
		MaskXY->Input.Expression = WorldPos;
		Mat->Expressions.Add(MaskXY);

		UMaterialExpressionDivide* TopUV = NewObject<UMaterialExpressionDivide>(Mat);
		TopUV->A.Expression = MaskXY;
		TopUV->B.Expression = ConstTile;
		Mat->Expressions.Add(TopUV);

		UMaterialExpressionTextureSample* TopSample = NewObject<UMaterialExpressionTextureSample>(Mat);
		TopSample->Texture = TopTex;
		TopSample->SamplerType = SAMPLERTYPE_Color;
		TopSample->Coordinates.Expression = TopUV;
		Mat->Expressions.Add(TopSample);

		UMaterialExpressionConstant3Vector* TopTintConst = NewObject<UMaterialExpressionConstant3Vector>(Mat);
		TopTintConst->Constant = TopTint;
		Mat->Expressions.Add(TopTintConst);

		UMaterialExpressionMultiply* TopColor = NewObject<UMaterialExpressionMultiply>(Mat);
		TopColor->A.Expression = TopSample;
		TopColor->A.Mask = 1; TopColor->A.MaskR = 1; TopColor->A.MaskG = 1; TopColor->A.MaskB = 1; TopColor->A.MaskA = 0;
		TopColor->B.Expression = TopTintConst;
		Mat->Expressions.Add(TopColor);

		// Side UV = (WorldPos.Y, -WorldPos.Z) / TileSize
		UMaterialExpressionComponentMask* MaskY = NewObject<UMaterialExpressionComponentMask>(Mat);
		MaskY->R = 0; MaskY->G = 1; MaskY->B = 0; MaskY->A = 0;
		MaskY->Input.Expression = WorldPos;
		Mat->Expressions.Add(MaskY);

		UMaterialExpressionComponentMask* MaskZ = NewObject<UMaterialExpressionComponentMask>(Mat);
		MaskZ->R = 0; MaskZ->G = 0; MaskZ->B = 1; MaskZ->A = 0;
		MaskZ->Input.Expression = WorldPos;
		Mat->Expressions.Add(MaskZ);

		UMaterialExpressionConstant* NegOne = NewObject<UMaterialExpressionConstant>(Mat);
		NegOne->R = -1.0f;
		Mat->Expressions.Add(NegOne);

		UMaterialExpressionMultiply* NegZ = NewObject<UMaterialExpressionMultiply>(Mat);
		NegZ->A.Expression = MaskZ;
		NegZ->B.Expression = NegOne;
		Mat->Expressions.Add(NegZ);

		UMaterialExpressionAppendVector* AppendYZ = NewObject<UMaterialExpressionAppendVector>(Mat);
		AppendYZ->A.Expression = MaskY;
		AppendYZ->B.Expression = NegZ;
		Mat->Expressions.Add(AppendYZ);

		UMaterialExpressionDivide* SideUV = NewObject<UMaterialExpressionDivide>(Mat);
		SideUV->A.Expression = AppendYZ;
		SideUV->B.Expression = ConstTile;
		Mat->Expressions.Add(SideUV);

		UMaterialExpressionTextureSample* SideSample = NewObject<UMaterialExpressionTextureSample>(Mat);
		SideSample->Texture = SideTex;
		SideSample->SamplerType = SAMPLERTYPE_Color;
		SideSample->Coordinates.Expression = SideUV;
		Mat->Expressions.Add(SideSample);

		UMaterialExpressionConstant3Vector* SideTintConst = NewObject<UMaterialExpressionConstant3Vector>(Mat);
		SideTintConst->Constant = SideTint;
		Mat->Expressions.Add(SideTintConst);

		UMaterialExpressionMultiply* SideColor = NewObject<UMaterialExpressionMultiply>(Mat);
		SideColor->A.Expression = SideSample;
		SideColor->A.Mask = 1; SideColor->A.MaskR = 1; SideColor->A.MaskG = 1; SideColor->A.MaskB = 1; SideColor->A.MaskA = 0;
		SideColor->B.Expression = SideTintConst;
		Mat->Expressions.Add(SideColor);

		// Blend side (Alpha=0) vs top (Alpha=1) via |VertexNormalWS.Z|
		UMaterialExpressionVertexNormalWS* VNormal = NewObject<UMaterialExpressionVertexNormalWS>(Mat);
		Mat->Expressions.Add(VNormal);

		UMaterialExpressionComponentMask* NormalZ = NewObject<UMaterialExpressionComponentMask>(Mat);
		NormalZ->R = 0; NormalZ->G = 0; NormalZ->B = 1; NormalZ->A = 0;
		NormalZ->Input.Expression = VNormal;
		Mat->Expressions.Add(NormalZ);

		UMaterialExpressionAbs* AbsNormalZ = NewObject<UMaterialExpressionAbs>(Mat);
		AbsNormalZ->Input.Expression = NormalZ;
		Mat->Expressions.Add(AbsNormalZ);

		UMaterialExpressionLinearInterpolate* FinalBase = NewObject<UMaterialExpressionLinearInterpolate>(Mat);
		FinalBase->A.Expression = SideColor;
		FinalBase->B.Expression = TopColor;
		FinalBase->Alpha.Expression = AbsNormalZ;
		Mat->Expressions.Add(FinalBase);

		UMaterialExpressionConstant* RoughConst = NewObject<UMaterialExpressionConstant>(Mat);
		RoughConst->R = 0.94f;
		Mat->Expressions.Add(RoughConst);

		UMaterialExpressionConstant* SpecConst = NewObject<UMaterialExpressionConstant>(Mat);
		SpecConst->R = 0.05f;
		Mat->Expressions.Add(SpecConst);

		Mat->BaseColor.Expression = FinalBase;
		Mat->Roughness.Expression = RoughConst;
		Mat->Specular.Expression = SpecConst;

		Mat->PreEditChange(nullptr);
		Mat->PostEditChange();
		SaveAssetPkg(Mat);
		return Mat;
	}

	bool FixupAndSaveBP(const TCHAR* BPPath)
	{
		UBlueprint* BP = LoadObject<UBlueprint>(nullptr, BPPath);
		if (!BP || !BP->GeneratedClass || !BP->ParentClass)
		{
			UE_LOG(LogTemp, Error, TEXT("ProjetoBuildLevels: Missing BP %s"), BPPath);
			return false;
		}
		FKismetEditorUtilities::CompileBlueprint(BP);
		if (BP->Status == BS_Error)
		{
			UE_LOG(LogTemp, Error, TEXT("ProjetoBuildLevels: Compile error in %s"), BPPath);
			return false;
		}

		UObject* BPCDO = BP->GeneratedClass->GetDefaultObject(false);
		UObject* ParentCDO = BP->ParentClass->GetDefaultObject(false);
		if (BPCDO && ParentCDO)
		{
			for (TFieldIterator<FObjectProperty> PropIt(BP->ParentClass); PropIt; ++PropIt)
			{
				FObjectProperty* ObjProp = *PropIt;
				if (!ObjProp || !ObjProp->PropertyClass || !ObjProp->PropertyClass->IsChildOf(UActorComponent::StaticClass())) continue;
				UActorComponent* ParentComp = Cast<UActorComponent>(ObjProp->GetObjectPropertyValue_InContainer(ParentCDO));
				if (!IsValid(ParentComp)) continue;
				UActorComponent* CurComp = Cast<UActorComponent>(ObjProp->GetObjectPropertyValue_InContainer(BPCDO));
				if (!IsValid(CurComp) || CurComp->GetOuter() != BPCDO || CurComp->CreationMethod != EComponentCreationMethod::Native)
				{
					if (UActorComponent* NativeSubobj = Cast<UActorComponent>(BPCDO->GetDefaultSubobjectByName(ParentComp->GetFName())))
					{
						ObjProp->SetObjectPropertyValue_InContainer(BPCDO, NativeSubobj);
					}
				}
			}
			if (AActor* ActorBPCDO = Cast<AActor>(BPCDO))
			{
				if (AActor* ActorParentCDO = Cast<AActor>(ParentCDO))
				{
					if (USceneComponent* ParentRoot = ActorParentCDO->GetRootComponent())
					{
						if (USceneComponent* NativeRoot = Cast<USceneComponent>(BPCDO->GetDefaultSubobjectByName(ParentRoot->GetFName())))
						{
							ActorBPCDO->SetRootComponent(NativeRoot);
						}
					}
				}
			}
			BPCDO->MarkPackageDirty();
		}

		return SaveAssetPkg(BP);
	}

	template<typename TActor>
	TActor* SpawnRawActor(ULevel* Level, UClass* ActorClass, const FString& BaseName, const FVector& Loc, const FRotator& Rot = FRotator::ZeroRotator, const FVector& Scale = FVector::OneVector, const FName Folder = NAME_None)
	{
		if (!Level || !ActorClass) return nullptr;
		const FName UniqueName = MakeUniqueObjectName(Level, ActorClass, FName(*BaseName));
		AActor* NewActor = NewObject<AActor>(Level, ActorClass, UniqueName, RF_Transactional);
		if (!NewActor) return nullptr;

		Level->Actors.Add(NewActor);
		Level->ActorsForGC.Add(NewActor);

		if (USceneComponent* Root = NewActor->GetRootComponent())
		{
			Root->SetRelativeLocation(Loc);
			Root->SetRelativeRotation(Rot);
			Root->SetRelativeScale3D(Scale);
		}
		NewActor->SetActorLabel(BaseName, false);
		if (!Folder.IsNone())
		{
			NewActor->SetFolderPath(Folder);
		}
		NewActor->MarkPackageDirty();
		return Cast<TActor>(NewActor);
	}

	void ClearLevelForRebuild(UWorld* World, ULevel* Level)
	{
		ABrush* DefaultBrush = World ? World->GetDefaultBrush() : nullptr;

		if (Level->Model)
		{
			Level->Model->EmptyModel(1, 1);
		}
		for (UModelComponent* MC : Level->ModelComponents)
		{
			if (IsValid(MC))
			{
				MC->DestroyComponent();
			}
		}
		Level->ModelComponents.Empty();

		TArray<AActor*> ToRemove;
		for (AActor* A : Level->Actors)
		{
			if (!A) continue;
			const FString ClassPath = A->GetClass()->GetPathName();

			if (A->IsA<AWorldSettings>() ||
				A == DefaultBrush ||
				A->IsA<ADefaultPhysicsVolume>() ||
				ClassPath.Contains(TEXT("musica_fase_bp")) ||
				ClassPath.Contains(TEXT("LevelScriptActor")))
			{
				continue;
			}

			if (A->IsA<ABrush>() ||
				A->IsA<AStaticMeshActor>() ||
				A->IsA<APaperSpriteActor>() ||
				A->IsA<ACameraActor>() ||
				A->IsA<APlayerStart>() ||
				A->IsA<ADirectionalLight>() ||
				A->IsA<ASkyLight>() ||
				A->IsA<APointLight>() ||
				A->IsA<AExponentialHeightFog>() ||
				A->IsA<APostProcessVolume>() ||
				ClassPath.Contains(TEXT("bp_mainMenuMusicPlayer")) ||
				ClassPath.Contains(TEXT("BP_Sky_Sphere")) ||
				ClassPath.StartsWith(TEXT("/Game/blueprints/")) ||
				ClassPath.StartsWith(TEXT("/Game/ASSETS/Textures/")) ||
				ClassPath.StartsWith(TEXT("/Game/ASSETS/Overhaul/")) ||
				ClassPath.StartsWith(TEXT("/Script/ProjetoFinal.")))
			{
				ToRemove.Add(A);
			}
		}

		for (AActor* Old : ToRemove)
		{
			Level->Actors.Remove(Old);
			Level->ActorsForGC.Remove(Old);
			Old->Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors | REN_NonTransactional | REN_ForceNoResetLoaders);
			Old->MarkPendingKill();
		}
	}

	AStaticMeshActor* AddPlatformBox(ULevel* Level, const FLevelAssets& Assets, const FString& Name,
		float YStart, float YEnd, float ZTop, float ThicknessZ, float DepthX, float CenterX, UMaterialInterface* Mat, bool bCollision = true, bool bHidden = false)
	{
		const float WidthY = YEnd - YStart;
		const float CenterY = 0.5f * (YStart + YEnd);
		const float CenterZ = ZTop - 0.5f * ThicknessZ;
		const FVector Scale(DepthX / 100.0f, WidthY / 100.0f, ThicknessZ / 100.0f);

		AStaticMeshActor* SMA = SpawnRawActor<AStaticMeshActor>(Level, AStaticMeshActor::StaticClass(), Name,
			FVector(CenterX, CenterY, CenterZ), FRotator::ZeroRotator, Scale, TEXT("Geometry"));
		if (SMA && SMA->GetStaticMeshComponent())
		{
			UStaticMeshComponent* SMC = SMA->GetStaticMeshComponent();
			SMC->SetStaticMesh(Assets.CubeMesh);
			if (Mat)
			{
				SMC->SetMaterial(0, Mat);
			}
			SMC->SetCollisionProfileName(bCollision ? TEXT("BlockAll") : TEXT("NoCollision"));
			if (bHidden)
			{
				SMA->SetActorHiddenInGame(true);
				SMC->SetVisibility(false);
				SMC->SetCastShadow(false);
			}
		}
		return SMA;
	}

	void AddGroundSlab(ULevel* Level, const FLevelAssets& Assets, const FString& Name,
		float YStart, float YEnd, float ZTop, UMaterialInterface* BodyMat, UMaterialInterface* TopCapMat)
	{
		AddPlatformBox(Level, Assets, Name + TEXT("_Cap"), YStart - 6.0f, YEnd + 6.0f, ZTop, 28.0f, 660.0f, 1780.0f, TopCapMat, true);
		AddPlatformBox(Level, Assets, Name + TEXT("_Body"), YStart, YEnd, ZTop - 28.5f, 700.0f, 636.0f, 1780.0f, BodyMat, true);
	}

	void AddFloatingPlatform(ULevel* Level, const FLevelAssets& Assets, const FString& Name,
		float YStart, float YEnd, float ZTop, UMaterialInterface* Mat)
	{
		AddPlatformBox(Level, Assets, Name, YStart, YEnd, ZTop, 36.0f, 240.0f, 1740.0f, Mat, true);
	}

	void AddInvisibleBounds(ULevel* Level, const FLevelAssets& Assets, float PlayMinY, float PlayMaxY)
	{
		AddPlatformBox(Level, Assets, TEXT("Bound_LeftWall"), PlayMinY - 120.0f, PlayMinY, 1300.0f, 2400.0f, 500.0f, 1740.0f, nullptr, true, true);
		AddPlatformBox(Level, Assets, TEXT("Bound_RightWall"), PlayMaxY, PlayMaxY + 120.0f, 1300.0f, 2400.0f, 500.0f, 1740.0f, nullptr, true, true);
		AddPlatformBox(Level, Assets, TEXT("Bound_Ceiling"), PlayMinY - 200.0f, PlayMaxY + 200.0f, 1180.0f, 120.0f, 500.0f, 1740.0f, nullptr, true, true);
	}

	// Upright plane facing -X camera using WorldPosition-mapped pixel-art parallax material (zero stretch, seamless Y wrap)
	void AddWorldBackdropPlane(ULevel* Level, const FLevelAssets& Assets, const FString& Name, UMaterialInterface* Mat,
		float XPos, float YStart, float YEnd, float PlaneBottomZ, float PlaneTopZ)
	{
		if (!Assets.PlaneMesh || !Mat) return;
		const float WidthY = YEnd - YStart;
		const float HeightZ = PlaneTopZ - PlaneBottomZ;
		const float CenterY = 0.5f * (YStart + YEnd);
		const float CenterZ = 0.5f * (PlaneTopZ + PlaneBottomZ);

		AStaticMeshActor* Panel = SpawnRawActor<AStaticMeshActor>(Level, AStaticMeshActor::StaticClass(), Name,
			FVector(XPos, CenterY, CenterZ), FRotator(90.0f, 0.0f, 0.0f), FVector(HeightZ / 100.0f, WidthY / 100.0f, 1.0f), TEXT("Scenery/Parallax"));
		if (Panel && Panel->GetStaticMeshComponent())
		{
			UStaticMeshComponent* SMC = Panel->GetStaticMeshComponent();
			SMC->SetStaticMesh(Assets.PlaneMesh);
			SMC->SetMaterial(0, Mat);
			SMC->SetCollisionProfileName(TEXT("NoCollision"));
			SMC->SetCastShadow(false);
		}
	}

	void AddPointLight(ULevel* Level, const FString& Name, const FVector& Loc, const FLinearColor& Color, float Intensity, float Radius)
	{
		if (APointLight* PL = SpawnRawActor<APointLight>(Level, APointLight::StaticClass(), Name, Loc, FRotator::ZeroRotator, FVector::OneVector, TEXT("Lighting")))
		{
			if (UPointLightComponent* PLC = Cast<UPointLightComponent>(PL->GetLightComponent()))
			{
				PLC->SetLightColor(Color, true);
				PLC->SetIntensity(Intensity);
				PLC->SetAttenuationRadius(Radius);
				PLC->CastShadows = false;
			}
		}
	}

	void AddAtmosphere(ULevel* Level, const FRotator& SunRot, const FLinearColor& SunCol, float SunIntensity,
		const FLinearColor& SkyCol, float SkyIntensity, const FLinearColor& FogCol, float FogDensity,
		float BloomIntensity, float VignetteIntensity)
	{
		if (ADirectionalLight* DL = SpawnRawActor<ADirectionalLight>(Level, ADirectionalLight::StaticClass(), TEXT("SunLight"), FVector(0.0f, 0.0f, 800.0f), SunRot, FVector::OneVector, TEXT("Lighting")))
		{
			if (UDirectionalLightComponent* DLC = DL->GetComponent())
			{
				DLC->SetLightColor(SunCol, true);
				DLC->SetIntensity(SunIntensity);
				DLC->SetCastShadows(true);
			}
		}

		if (ASkyLight* SL = SpawnRawActor<ASkyLight>(Level, ASkyLight::StaticClass(), TEXT("SkyLight"), FVector(0.0f, 0.0f, 600.0f), FRotator::ZeroRotator, FVector::OneVector, TEXT("Lighting")))
		{
			if (USkyLightComponent* SLC = SL->GetLightComponent())
			{
				SLC->SetLightColor(SkyCol);
				SLC->SetIntensity(SkyIntensity);
			}
		}

		if (AExponentialHeightFog* Fog = SpawnRawActor<AExponentialHeightFog>(Level, AExponentialHeightFog::StaticClass(), TEXT("HeightFog"), FVector(0.0f, 0.0f, 120.0f), FRotator::ZeroRotator, FVector::OneVector, TEXT("Lighting")))
		{
			if (UExponentialHeightFogComponent* FC = Fog->GetComponent())
			{
				FC->SetFogDensity(FogDensity);
				FC->SetFogInscatteringColor(FogCol);
			}
		}

		if (APostProcessVolume* PPV = SpawnRawActor<APostProcessVolume>(Level, APostProcessVolume::StaticClass(), TEXT("GlobalPostProcess"), FVector::ZeroVector, FRotator::ZeroRotator, FVector::OneVector, TEXT("Lighting")))
		{
			PPV->bUnbound = 1;
			PPV->Settings.bOverride_BloomIntensity = 1;
			PPV->Settings.BloomIntensity = BloomIntensity;
			PPV->Settings.bOverride_VignetteIntensity = 1;
			PPV->Settings.VignetteIntensity = VignetteIntensity;
			// Lock auto-exposure so dark gothic scenes stay rich and never blow out fog into neon cyan
			PPV->Settings.bOverride_AutoExposureMinBrightness = 1;
			PPV->Settings.AutoExposureMinBrightness = 1.0f;
			PPV->Settings.bOverride_AutoExposureMaxBrightness = 1;
			PPV->Settings.AutoExposureMaxBrightness = 1.0f;
			PPV->Settings.bOverride_AutoExposureBias = 1;
			PPV->Settings.AutoExposureBias = 0.0f;
		}
	}

	// Places an extruded 2.5D ASpriteDepthActor (sprite_depth_bp) grounded mathematically flush on ZGround!
	// Uses world-space slice stepping (WorldSliceStepCm / ScaleVal) so 3D thickness stays crisp and solid at any scale.
	void AddDepthSpritePropObj(ULevel* Level, const FLevelAssets& Assets, const FString& Name, UPaperSprite* Spr,
		float XPos, float YPos, float ZGround, float ScaleVal, int32 DepthSlices = 8, float WorldSliceStepCm = 7.5f,
		const FLinearColor& Tint = FLinearColor::White, float BackBrightness = 0.66f, float ExtraZOffset = 0.0f, const FName Folder = TEXT("Scenery/DepthProps"))
	{
		if (!Spr || !Assets.SpriteDepthBP) return;

		const FBoxSphereBounds Bounds = Spr->GetRenderBounds();
		const float PivotToBottom = (Bounds.BoxExtent.Z - Bounds.Origin.Z) * ScaleVal;
		const float ZPos = ZGround + PivotToBottom + ExtraZOffset;

		if (ASpriteDepthActor* DepthActor = SpawnRawActor<ASpriteDepthActor>(Level, Assets.SpriteDepthBP, Name,
			FVector(XPos, YPos, ZPos), FRotator(0.0f, 90.0f, 0.0f), FVector(ScaleVal), Folder))
		{
			DepthActor->Sprite = Spr;
			DepthActor->DepthQuantity = FMath::Clamp(DepthSlices, 0, 32);
			DepthActor->DepthDistance = WorldSliceStepCm / FMath::Max(0.1f, ScaleVal);
			DepthActor->SpriteTint = Tint;
			DepthActor->BackSliceBrightness = BackBrightness;
			DepthActor->bStackBackward = true;
			DepthActor->RefreshDepthSprites();
		}
	}

	void AddDepthSpritePropPath(ULevel* Level, const FLevelAssets& Assets, const FString& Name, const TCHAR* SpritePath,
		float XPos, float YPos, float ZGround, float ScaleVal, int32 DepthSlices = 8, float WorldSliceStepCm = 7.5f,
		const FLinearColor& Tint = FLinearColor::White, float BackBrightness = 0.66f, float ExtraZOffset = 0.0f, const FName Folder = TEXT("Scenery/DepthProps"))
	{
		UPaperSprite* Spr = LoadObject<UPaperSprite>(nullptr, SpritePath);
		if (!Spr)
		{
			UE_LOG(LogTemp, Warning, TEXT("ProjetoBuildLevels: Missing sprite %s"), SpritePath);
			return;
		}
		AddDepthSpritePropObj(Level, Assets, Name, Spr, XPos, YPos, ZGround, ScaleVal, DepthSlices, WorldSliceStepCm, Tint, BackBrightness, ExtraZOffset, Folder);
	}

	// Lightweight flat grounded sprite for small grass tufts / roadside trim along floor edges
	void AddFlatTrimSprite(ULevel* Level, const FString& Name, UPaperSprite* Spr,
		float XPos, float YPos, float ZGround, float ScaleVal, const FLinearColor& Tint = FLinearColor::White, float ExtraZOffset = 0.0f)
	{
		if (!Spr) return;
		const FBoxSphereBounds Bounds = Spr->GetRenderBounds();
		const float PivotToBottom = (Bounds.BoxExtent.Z - Bounds.Origin.Z) * ScaleVal;
		const float ZPos = ZGround + PivotToBottom + ExtraZOffset;

		if (APaperSpriteActor* Actor = SpawnRawActor<APaperSpriteActor>(Level, APaperSpriteActor::StaticClass(), Name,
			FVector(XPos, YPos, ZPos), FRotator(0.0f, 90.0f, 0.0f), FVector(ScaleVal), TEXT("Scenery/GroundTrim")))
		{
			if (UPaperSpriteComponent* Comp = Actor->GetRenderComponent())
			{
				Comp->SetSprite(Spr);
				Comp->SetSpriteColor(Tint);
				Comp->SetCollisionProfileName(TEXT("NoCollision"));
				Comp->SetCastShadow(false);
			}
		}
	}

	void AddCoin(ULevel* Level, const FLevelAssets& Assets, const FString& Name, float Y, float Z, int32 Val = 1)
	{
		if (ACoinActor* Coin = SpawnRawActor<ACoinActor>(Level, Assets.CoinBP, Name, FVector(1740.0f, Y, Z), FRotator::ZeroRotator, FVector::OneVector, TEXT("Pickups")))
		{
			if (FIntProperty* Prop = FindFProperty<FIntProperty>(ACoinActor::StaticClass(), TEXT("Value")))
			{
				Prop->SetPropertyValue_InContainer(Coin, Val);
			}
		}
	}

	void AddCoinArc(ULevel* Level, const FLevelAssets& Assets, const FString& Prefix, float Y0, float Y1, float ZBase, float ZPeak, int32 Count)
	{
		for (int32 i = 0; i < Count; ++i)
		{
			const float T = (Count > 1) ? (static_cast<float>(i) / static_cast<float>(Count - 1)) : 0.5f;
			const float Y = FMath::Lerp(Y0, Y1, T);
			const float Arc = 4.0f * T * (1.0f - T);
			const float Z = FMath::Lerp(ZBase, ZPeak, Arc);
			AddCoin(Level, Assets, FString::Printf(TEXT("%s_%d"), *Prefix, i + 1), Y, Z);
		}
	}

	void AddEnemy(ULevel* Level, const FLevelAssets& Assets, const FString& Name, float Y, float Z,
		UPaperFlipbook* FB, EEnemyArchetype Type, bool bFlying, float Speed, float PatrolDist, int32 HP, bool bFaceLeft = false)
	{
		if (AInimigoActor* Enemy = SpawnRawActor<AInimigoActor>(Level, Assets.EnemyBP, Name, FVector(1740.0f, Y, Z), FRotator::ZeroRotator, FVector::OneVector, TEXT("Enemies")))
		{
			Enemy->Archetype = Type;
			Enemy->FlipbookInimigo = FB;
			Enemy->bVoando = bFlying;
			Enemy->Velocidade = Speed;
			Enemy->DistanciaPatrulha = PatrolDist;
			Enemy->Vida = HP;
			Enemy->bSpriteOlhaEsquerda = bFaceLeft;
			if (IsValid(Enemy->FlipbookInimigo1) && IsValid(FB))
			{
				Enemy->FlipbookInimigo1->SetFlipbook(FB);
				Enemy->FlipbookInimigo1->SetRelativeRotation(FRotator(0.0f, bFaceLeft ? -90.0f : 90.0f, 0.0f));
				if (Type == EEnemyArchetype::Ogre)
				{
					Enemy->FlipbookInimigo1->SetRelativeScale3D(FVector(1.35f));
				}
			}
		}
	}

	void AddGate(ULevel* Level, const FLevelAssets& Assets, const FString& Name, float Y, float ZTop, FName NextLevel, bool bFinal)
	{
		if (AGateActor* Gate = SpawnRawActor<AGateActor>(Level, Assets.GateBP, Name, FVector(1740.0f, Y, ZTop), FRotator::ZeroRotator, FVector::OneVector, TEXT("Gameplay")))
		{
			Gate->ProximoNivel = NextLevel;
			Gate->MoedasNecessarias = 0;
			Gate->bUltimoNivel = bFinal;
			if (IsValid(Gate->GateArchSprite) && IsValid(Assets.SprDoorOpened))
			{
				Gate->GateArchSprite->SetSprite(Assets.SprDoorOpened);
				Gate->GateArchSprite->SetRelativeLocation(FVector(4.0f, 0.0f, 92.4f));
				Gate->GateArchSprite->SetRelativeScale3D(FVector(5.6f, 5.6f, 5.6f));
			}
			if (IsValid(Gate->GatePortcullisSprite) && IsValid(Assets.SprDoorClosed))
			{
				Gate->GatePortcullisSprite->SetSprite(Assets.SprDoorClosed);
				Gate->GatePortcullisSprite->SetRelativeLocation(FVector(-4.0f, 0.0f, 92.4f));
				Gate->GatePortcullisSprite->SetRelativeScale3D(FVector(5.6f, 5.6f, 5.6f));
			}
		}
	}

	void AddHazard(ULevel* Level, const FString& Name, float Y, float ZTop)
	{
		SpawnRawActor<AHazardActor>(Level, AHazardActor::StaticClass(), Name, FVector(1740.0f, Y, ZTop + 26.0f), FRotator::ZeroRotator, FVector::OneVector, TEXT("Hazards"));
	}

	void AddMovingPlatform(ULevel* Level, const FLevelAssets& Assets, const FString& Name, float Y, float ZTop,
		const FVector& MoveOffset, float Speed, float Phase, UMaterialInterface* Mat, float ScaleY = 2.6f)
	{
		if (AMovingPlatformActor* MP = SpawnRawActor<AMovingPlatformActor>(Level, AMovingPlatformActor::StaticClass(), Name,
			FVector(1740.0f, Y, ZTop - 22.0f), FRotator::ZeroRotator, FVector::OneVector, TEXT("Platforms")))
		{
			MP->MoveOffset = MoveOffset;
			MP->MoveSpeed = Speed;
			MP->PhaseOffset = Phase;
			MP->PlatformScale = FVector(2.5f, ScaleY, 0.44f);
			MP->PlatformMaterial = Mat;
			if (IsValid(MP->PlatformMesh))
			{
				MP->PlatformMesh->SetRelativeScale3D(MP->PlatformScale);
				if (Mat) MP->PlatformMesh->SetMaterial(0, Mat);
			}
		}
	}

	void AddBouncePad(ULevel* Level, const FString& Name, float Y, float ZTop, float LaunchZ = 1360.0f)
	{
		if (ABouncePadActor* BP = SpawnRawActor<ABouncePadActor>(Level, ABouncePadActor::StaticClass(), Name,
			FVector(1740.0f, Y, ZTop + 22.0f), FRotator::ZeroRotator, FVector::OneVector, TEXT("Gameplay")))
		{
			BP->LaunchVelocityZ = LaunchZ;
		}
	}

	void AddChest(ULevel* Level, const FString& Name, float Y, float ZTop, int32 Coins = 3, bool bHeart = false)
	{
		if (ADestructibleCrateActor* Chest = SpawnRawActor<ADestructibleCrateActor>(Level, ADestructibleCrateActor::StaticClass(), Name,
			FVector(1740.0f, Y, ZTop + ADestructibleCrateActor::DefaultWorldHeightCm * 0.5f), FRotator::ZeroRotator, FVector::OneVector, TEXT("Pickups")))
		{
			Chest->CoinDropCount = Coins;
			Chest->bDropsHeart = bHeart;
		}
	}

	void AddCheckpoint(ULevel* Level, const FLevelAssets& Assets, const FString& Name, float Y, float ZTop)
	{
		if (ACheckpointActor* CP = SpawnRawActor<ACheckpointActor>(Level, ACheckpointActor::StaticClass(), Name, FVector(1740.0f, Y, ZTop + 36.0f), FRotator::ZeroRotator, FVector::OneVector, TEXT("Gameplay")))
		{
			if (IsValid(CP->BrazierSprite) && IsValid(Assets.SprCheckpointBrazier))
			{
				CP->BrazierSprite->SetSprite(Assets.SprCheckpointBrazier);
				CP->BrazierSprite->SetRelativeLocation(FVector(0.0f, 0.0f, 12.0f));
				CP->BrazierSprite->SetRelativeScale3D(FVector(1.85f, 1.85f, 1.85f));
			}
		}
	}

	void AddPlayerWithBounds(ULevel* Level, const FLevelAssets& Assets, float SpawnY, float SpawnZ, float PlayMinY, float PlayMaxY)
	{
		if (ARatinhoCharacter* Player = SpawnRawActor<ARatinhoCharacter>(Level, Assets.PlayerBP, TEXT("ratinho_bp"),
			FVector(1740.0f, SpawnY, SpawnZ), FRotator::ZeroRotator, FVector::OneVector, TEXT("Player")))
		{
			Player->LevelMinY = PlayMinY + 34.0f;
			Player->LevelMaxY = PlayMaxY - 34.0f;
			Player->CameraEdgeMarginY = 580.0f;
		}
	}

	bool SaveLevelMap(UPackage* MapPkg, UWorld* World, const FString& MapPath)
	{
		FString MapFilename;
		if (!FPackageName::TryConvertLongPackageNameToFilename(MapPath, MapFilename, FPackageName::GetMapPackageExtension()))
		{
			UE_LOG(LogTemp, Error, TEXT("ProjetoBuildLevels: Cannot resolve %s"), *MapPath);
			return false;
		}
		MapPkg->MarkPackageDirty();
		if (!UPackage::SavePackage(MapPkg, World, RF_NoFlags, *MapFilename, GError, nullptr, false, true, SAVE_NoError))
		{
			UE_LOG(LogTemp, Error, TEXT("ProjetoBuildLevels: Failed saving %s"), *MapPath);
			return false;
		}
		UE_LOG(LogTemp, Display, TEXT("ProjetoBuildLevels: Built and saved %s"), *MapPath);
		return true;
	}

	// =========================================================================
	// LEVEL 0: 0-menu — Mountain Dusk Twilight Village & Distant Castle Diorama
	// =========================================================================
	bool BuildMenuMap(const FLevelAssets& Assets)
	{
		const FString MapPath = TEXT("/Game/LEVELS/0-menu");
		UPackage* Pkg = LoadPackage(nullptr, *MapPath, LOAD_None);
		UWorld* World = Pkg ? UWorld::FindWorldInPackage(Pkg) : nullptr;
		if (!World || !World->PersistentLevel) return false;
		ULevel* Level = World->PersistentLevel;

		ClearLevelForRebuild(World, Level);
		if (AWorldSettings* WS = World->GetWorldSettings())
		{
			WS->KillZ = -1500.0f;
		}

		// Warm amber-dusk twilight lighting matching the Mountain Dusk pixel sky + relic UI
		AddAtmosphere(Level, FRotator(-22.0f, -36.0f, 0.0f), FLinearColor(1.0f, 0.78f, 0.56f), 2.15f,
			FLinearColor(0.48f, 0.42f, 0.74f), 1.25f, FLinearColor(0.06f, 0.04f, 0.10f), 0.00015f, 0.45f, 0.28f);

		// 5-Layer Crisp Pixel-Art Mountain Dusk Parallax
		AddWorldBackdropPlane(Level, Assets, TEXT("Menu_BG_Sky"), Assets.MatMenuSky, 5200.0f, -4500.0f, 5200.0f, -800.0f, 2600.0f);
		AddWorldBackdropPlane(Level, Assets, TEXT("Menu_BG_FarClouds"), Assets.MatMenuFarClouds, 4800.0f, -4400.0f, 5100.0f, -600.0f, 2400.0f);
		AddWorldBackdropPlane(Level, Assets, TEXT("Menu_BG_FarMtns"), Assets.MatMenuFarMtns, 4350.0f, -4200.0f, 4900.0f, -500.0f, 2000.0f);
		AddWorldBackdropPlane(Level, Assets, TEXT("Menu_BG_Mtns"), Assets.MatMenuMtns, 3850.0f, -4000.0f, 4700.0f, -450.0f, 1700.0f);
		AddWorldBackdropPlane(Level, Assets, TEXT("Menu_BG_Trees"), Assets.MatMenuTrees, 3350.0f, -3800.0f, 4500.0f, -400.0f, 1300.0f);

		// Grounded Pixel-Art Grass Terrace
		AddGroundSlab(Level, Assets, TEXT("Menu_Terrace"), -2600.0f, 2800.0f, 0.0f, Assets.MatVillaDirt, Assets.MatVillaGrassCap);

		// 2.5D Extruded Village + Distant Gothic Castle Diorama framed opposite the left UI menu
		const FLinearColor DuskMidTint(0.84f, 0.78f, 0.90f, 1.0f);
		const FLinearColor DuskFarTint(0.68f, 0.62f, 0.80f, 1.0f);

		AddDepthSpritePropPath(Level, Assets, TEXT("Menu_CastleKeep"), TEXT("/Game/ASSETS/Textures/castle-keep_Sprite.castle-keep_Sprite"),
			2960.0f, 560.0f, 0.0f, 5.2f, 10, 9.0f, DuskFarTint, 0.58f);
		AddDepthSpritePropPath(Level, Assets, TEXT("Menu_CastleTower"), TEXT("/Game/ASSETS/Textures/castle-tower_Sprite.castle-tower_Sprite"),
			2860.0f, 1040.0f, 0.0f, 4.6f, 9, 8.5f, DuskFarTint, 0.58f);

		AddDepthSpritePropObj(Level, Assets, TEXT("Menu_WoodenHouse"), Assets.SprVillaWoodenHouse, 2140.0f, 270.0f, 0.0f, 3.8f, 10, 8.0f, FLinearColor(0.96f, 0.92f, 0.90f, 1.0f), 0.65f);
		AddDepthSpritePropObj(Level, Assets, TEXT("Menu_PlantHouse"), Assets.SprVillaPlantHouse, 2280.0f, 750.0f, 0.0f, 3.6f, 10, 8.0f, FLinearColor(0.92f, 0.88f, 0.92f, 1.0f), 0.64f);
		AddDepthSpritePropObj(Level, Assets, TEXT("Menu_Cottage"), Assets.SprVillaHouse, 2520.0f, 50.0f, 0.0f, 3.5f, 9, 8.0f, DuskMidTint, 0.62f);

		AddDepthSpritePropObj(Level, Assets, TEXT("Menu_CountryTree_R"), Assets.SprVillaCountryTree, 2460.0f, 1140.0f, 0.0f, 4.4f, 7, 8.0f, DuskMidTint, 0.65f);
		AddDepthSpritePropObj(Level, Assets, TEXT("Menu_Pine_L1"), Assets.SprVillaPine, 2420.0f, -380.0f, 0.0f, 4.4f, 7, 8.0f, DuskMidTint, 0.62f);
		AddDepthSpritePropObj(Level, Assets, TEXT("Menu_Tree_R1"), Assets.SprVillaTree, 2120.0f, 1040.0f, 0.0f, 3.8f, 7, 7.5f, FLinearColor(0.92f, 0.90f, 0.94f, 1.0f), 0.65f);

		AddDepthSpritePropObj(Level, Assets, TEXT("Menu_Bush_1"), Assets.SprVillaBush, 1930.0f, 60.0f, 0.0f, 2.3f, 5, 6.0f);
		AddDepthSpritePropObj(Level, Assets, TEXT("Menu_Bush_2"), Assets.SprVillaBush, 1960.0f, 520.0f, 0.0f, 2.1f, 5, 6.0f);
		AddDepthSpritePropPath(Level, Assets, TEXT("Menu_Sign"), TEXT("/Game/ASSETS/Textures/sign_Sprite.sign_Sprite"), 1870.0f, -80.0f, 0.0f, 2.6f, 4, 5.0f);
		AddDepthSpritePropObj(Level, Assets, TEXT("Menu_TorchPlinth"), Assets.SprCastleTorchPlinth, 1850.0f, 180.0f, 0.0f, 1.7f, 5, 5.5f);

		// Grass blades along terrace edge
		for (int32 i = -6; i <= 10; ++i)
		{
			UPaperSprite* Tuft = (i % 2 == 0) ? Assets.SprVillaGrassTuftTall : Assets.SprVillaGrassTuftShort;
			AddFlatTrimSprite(Level, FString::Printf(TEXT("Menu_GrassTuft_%d"), i + 7), Tuft, 2040.0f, i * 165.0f, 0.0f, 3.2f, FLinearColor(0.82f, 0.86f, 0.88f, 1.0f));
		}

		AddPointLight(Level, TEXT("Menu_BrazierLight"), FVector(1740.0f, 180.0f, 110.0f), FLinearColor(1.0f, 0.64f, 0.24f), 9800.0f, 700.0f);
		AddPointLight(Level, TEXT("Menu_WindowGlow"), FVector(2020.0f, 360.0f, 160.0f), FLinearColor(1.0f, 0.76f, 0.42f), 8000.0f, 580.0f);

		SpawnRawActor<AMenuMusicPlayerActor>(Level, AMenuMusicPlayerActor::StaticClass(), TEXT("MenuMusicPlayer"), FVector::ZeroVector, FRotator::ZeroRotator, FVector::OneVector, TEXT("Audio"));

		if (ACameraActor* Cam = SpawnRawActor<ACameraActor>(Level, ACameraActor::StaticClass(), TEXT("Camera_Menu"),
			FVector(880.0f, 180.0f, 210.0f), FRotator(-6.0f, 0.0f, 0.0f), FVector::OneVector, TEXT("Camera")))
		{
			if (UCameraComponent* CC = Cam->GetCameraComponent())
			{
				CC->FieldOfView = 46.0f;
			}
		}

		return SaveLevelMap(Pkg, World, MapPath);
	}

	// =========================================================================
	// LEVEL 1: 1-villa — Sunlit Pixel-Art Countryside Village
	// (Country Platform Sky/Mountains + Forest + Sunny Land 3D Extruded Village)
	// =========================================================================
	bool BuildVillaMap(const FLevelAssets& Assets)
	{
		const FString MapPath = TEXT("/Game/LEVELS/1-villa");
		UPackage* Pkg = LoadPackage(nullptr, *MapPath, LOAD_None);
		UWorld* World = Pkg ? UWorld::FindWorldInPackage(Pkg) : nullptr;
		if (!World || !World->PersistentLevel) return false;
		ULevel* Level = World->PersistentLevel;

		ClearLevelForRebuild(World, Level);
		if (AWorldSettings* WS = World->GetWorldSettings())
		{
			WS->KillZ = -1500.0f;
		}

		const float PlayMinY = -2280.0f;
		const float PlayMaxY = 3380.0f;

		// Crisp sunlit countryside morning atmosphere (gentle depth haze so sky & mountains stay sharp)
		AddAtmosphere(Level, FRotator(-34.0f, -24.0f, 0.0f), FLinearColor(1.0f, 0.94f, 0.82f), 2.7f,
			FLinearColor(0.64f, 0.82f, 1.0f), 1.35f, FLinearColor(0.32f, 0.48f, 0.74f), 0.00008f, 0.28f, 0.14f);

		// Far Parallax Layer 1: Country Platform Sky, Clouds & Misty Blue Mountains (country-platform-back.png)
		AddWorldBackdropPlane(Level, Assets, TEXT("Villa_BG_SkyMountains"), Assets.MatVillaSkyMtns, 5000.0f, -6800.0f, 8200.0f, -1200.0f, 3400.0f);
		// Far-Mid Parallax Layer 2: Country Platform Silhouette Pine Forest (country-platform-forest.png)
		AddWorldBackdropPlane(Level, Assets, TEXT("Villa_BG_Forest"), Assets.MatVillaForest, 3750.0f, -6200.0f, 7600.0f, -900.0f, 2000.0f);

		// --- PLAYABLE GEOMETRY (IDENTICAL COLLISION & LAYOUT, NEW PIXEL-ART GRASS & DIRT FLOOR!) ---
		AddGroundSlab(Level, Assets, TEXT("Villa_Slab1"), -3850.0f, -1050.0f, 0.0f, Assets.MatVillaDirt, Assets.MatVillaGrassCap);
		AddGroundSlab(Level, Assets, TEXT("Villa_Slab2"), -830.0f, 420.0f, 40.0f, Assets.MatVillaDirt, Assets.MatVillaGrassCap);
		AddGroundSlab(Level, Assets, TEXT("Villa_Slab3"), 880.0f, 1950.0f, 20.0f, Assets.MatVillaDirt, Assets.MatVillaGrassCap);
		AddGroundSlab(Level, Assets, TEXT("Villa_Slab4"), 2190.0f, 4950.0f, 60.0f, Assets.MatVillaDirt, Assets.MatVillaGrassCap);

		AddInvisibleBounds(Level, Assets, PlayMinY, PlayMaxY);

		AddFloatingPlatform(Level, Assets, TEXT("Villa_Plat1"), -1750.0f, -1420.0f, 145.0f, Assets.MatVillaPlat);
		AddFloatingPlatform(Level, Assets, TEXT("Villa_Plat2"), -520.0f, -160.0f, 190.0f, Assets.MatVillaPlat);
		AddFloatingPlatform(Level, Assets, TEXT("Villa_SecretTreetop"), -320.0f, 60.0f, 410.0f, Assets.MatVillaGrassCap);
		AddFloatingPlatform(Level, Assets, TEXT("Villa_Plat3"), 1220.0f, 1620.0f, 180.0f, Assets.MatVillaPlat);
		AddFloatingPlatform(Level, Assets, TEXT("Villa_Plat4"), 2460.0f, 2820.0f, 210.0f, Assets.MatVillaPlat);

		// --- INTERACTIVE GAMEPLAY ACTORS (100% UNCHANGED) ---
		AddPlayerWithBounds(Level, Assets, -2120.0f, 88.0f, PlayMinY, PlayMaxY);

		AddChest(Level, TEXT("Villa_Chest1"), -1850.0f, 0.0f, 3, false);
		AddChest(Level, TEXT("Villa_SecretChest"), -130.0f, 410.0f, 4, true);
		AddBouncePad(Level, TEXT("Villa_Bounce1"), -190.0f, 190.0f, 1280.0f);
		AddHazard(Level, TEXT("Villa_Spike1"), 150.0f, 40.0f);
		AddMovingPlatform(Level, Assets, TEXT("Villa_BoatPlatform"), 470.0f, 45.0f, FVector(0.0f, 350.0f, 0.0f), 1.15f, 0.0f, Assets.MatVillaPlat, 2.4f);
		AddCheckpoint(Level, Assets, TEXT("Villa_Checkpoint"), 980.0f, 20.0f);
		AddHazard(Level, TEXT("Villa_Spike2"), 1420.0f, 20.0f);
		AddChest(Level, TEXT("Villa_Chest2"), 1780.0f, 20.0f, 3, true);
		AddGate(Level, Assets, TEXT("portao_para_burgo"), 3200.0f, 60.0f, FName(TEXT("2-burgo")), false);

		AddCoinArc(Level, Assets, TEXT("Villa_Chasm1Coin"), -1060.0f, -820.0f, 80.0f, 195.0f, 3);
		AddCoinArc(Level, Assets, TEXT("Villa_Plat1Coins"), -1690.0f, -1480.0f, 195.0f, 225.0f, 3);
		AddCoinArc(Level, Assets, TEXT("Villa_StreamCoins"), 480.0f, 820.0f, 125.0f, 240.0f, 3);
		AddCoinArc(Level, Assets, TEXT("Villa_Chasm3Coins"), 1950.0f, 2190.0f, 100.0f, 215.0f, 3);
		AddCoin(Level, Assets, TEXT("Villa_Plat3Coin1"), 1350.0f, 235.0f);
		AddCoin(Level, Assets, TEXT("Villa_Plat3Coin2"), 1490.0f, 235.0f);
		AddCoin(Level, Assets, TEXT("Villa_Plat4Coin1"), 2580.0f, 265.0f);
		AddCoin(Level, Assets, TEXT("Villa_Plat4Coin2"), 2700.0f, 265.0f);

		AddEnemy(Level, Assets, TEXT("esqueleto_villa_1"), -1380.0f, 52.0f, Assets.FB_Skeleton, EEnemyArchetype::Skeleton, false, 165.0f, 220.0f, 1);
		AddEnemy(Level, Assets, TEXT("morcego_villa_1"), -620.0f, 250.0f, Assets.FB_Bat, EEnemyArchetype::Bat, true, 195.0f, 250.0f, 1);
		AddEnemy(Level, Assets, TEXT("esqueleto_villa_2"), -260.0f, 92.0f, Assets.FB_Skeleton, EEnemyArchetype::Skeleton, false, 175.0f, 240.0f, 1);
		AddEnemy(Level, Assets, TEXT("hellhound_villa_1"), 1480.0f, 72.0f, Assets.FB_Hellhound, EEnemyArchetype::Hellhound, false, 235.0f, 260.0f, 2);
		AddEnemy(Level, Assets, TEXT("morcego_villa_2"), 1720.0f, 260.0f, Assets.FB_Bat, EEnemyArchetype::Bat, true, 210.0f, 260.0f, 1);
		AddEnemy(Level, Assets, TEXT("esqueleto_villa_3"), 2640.0f, 112.0f, Assets.FB_Skeleton, EEnemyArchetype::Skeleton, false, 190.0f, 250.0f, 2);

		// --- OVERHAULED 2.5D EXTRUDED MISE-EN-SCENE (ASpriteDepthActor / sprite_depth_bp) ---
		auto VillaGroundZ = [](float Y) -> float
		{
			if (Y < -950.0f) return 0.0f;
			if (Y < 600.0f) return 40.0f;
			if (Y < 2050.0f) return 20.0f;
			return 60.0f;
		};

		const FLinearColor NearTint(0.98f, 0.98f, 0.96f, 1.0f);
		const FLinearColor SecondRowTint(0.86f, 0.90f, 0.96f, 1.0f);
		const FLinearColor MidWoodTint(0.76f, 0.84f, 0.94f, 1.0f);

		// Primary Village Houses Row (X=2150..2220, chunky 3D extruded cottages!)
		AddDepthSpritePropPath(Level, Assets, TEXT("Villa_Sign"), TEXT("/Game/ASSETS/Textures/sign_Sprite.sign_Sprite"), 1920.0f, -1960.0f, 0.0f, 2.6f, 4, 5.0f, NearTint);
		AddDepthSpritePropObj(Level, Assets, TEXT("Villa_StrawHouse_1"), Assets.SprVillaStrawHouse, 2150.0f, -1620.0f, 0.0f, 3.8f, 11, 8.0f, NearTint, 0.66f);
		AddDepthSpritePropObj(Level, Assets, TEXT("Villa_WoodenHouse_1"), Assets.SprVillaWoodenHouse, 2160.0f, -450.0f, 40.0f, 3.9f, 11, 8.0f, NearTint, 0.66f);
		AddDepthSpritePropObj(Level, Assets, TEXT("Villa_House_Mid"), Assets.SprVillaHouse, 2180.0f, 160.0f, 40.0f, 3.6f, 10, 8.0f, NearTint, 0.66f);
		AddDepthSpritePropObj(Level, Assets, TEXT("Villa_TreeHouse_1"), Assets.SprVillaTreeHouse, 2190.0f, 1180.0f, 20.0f, 3.9f, 9, 8.0f, NearTint, 0.66f);
		AddDepthSpritePropObj(Level, Assets, TEXT("Villa_PlantHouse_1"), Assets.SprVillaPlantHouse, 2160.0f, 2480.0f, 60.0f, 3.8f, 11, 8.0f, NearTint, 0.66f);
		AddDepthSpritePropObj(Level, Assets, TEXT("Villa_StrawHouse_End"), Assets.SprVillaStrawHouse, 2180.0f, 3580.0f, 60.0f, 3.6f, 10, 8.0f, SecondRowTint, 0.64f);

		// Second Background Row of Village Cottages (X=2520..2600) for deep layered village skyline
		AddDepthSpritePropObj(Level, Assets, TEXT("Villa_BackHouse_1"), Assets.SprVillaHouse, 2540.0f, -2180.0f, 0.0f, 3.5f, 8, 7.5f, SecondRowTint, 0.64f);
		AddDepthSpritePropObj(Level, Assets, TEXT("Villa_BackPlantHouse"), Assets.SprVillaPlantHouse, 2560.0f, -1180.0f, 0.0f, 3.4f, 8, 7.5f, SecondRowTint, 0.64f);
		AddDepthSpritePropObj(Level, Assets, TEXT("Villa_BackWoodenHouse"), Assets.SprVillaWoodenHouse, 2560.0f, 1660.0f, 20.0f, 3.6f, 8, 7.5f, SecondRowTint, 0.64f);
		AddDepthSpritePropObj(Level, Assets, TEXT("Villa_BackHouse_2"), Assets.SprVillaHouse, 2540.0f, 2940.0f, 60.0f, 3.5f, 8, 7.5f, SecondRowTint, 0.64f);

		// Distant Castle Foreshadowing on Far Right Horizon
		AddDepthSpritePropPath(Level, Assets, TEXT("Villa_DistantKeep"), TEXT("/Game/ASSETS/Textures/castle-keep_Sprite.castle-keep_Sprite"),
			3160.0f, 4050.0f, 60.0f, 5.4f, 9, 9.0f, FLinearColor(0.72f, 0.78f, 0.92f, 1.0f), 0.62f);

		// Near-Background Village Trees (tree.png, pine.png, country-platform oak tree) — ALL 3D extruded!
		const float NearTreeYs[] = { -2680.0f, -2360.0f, -1980.0f, -1320.0f, -720.0f, -120.0f, 960.0f, 1520.0f, 1860.0f, 2240.0f, 2860.0f, 3360.0f, 3840.0f };
		for (int32 i = 0; i < UE_ARRAY_COUNT(NearTreeYs); ++i)
		{
			const float Y = NearTreeYs[i];
			const float ZG = VillaGroundZ(Y);
			UPaperSprite* TreeSpr = (i % 3 == 0) ? Assets.SprVillaTree : (i % 3 == 1) ? Assets.SprVillaPine : Assets.SprVillaCountryTree;
			const float X = 2340.0f + (i % 3) * 110.0f;
			const float Scale = (i % 3 == 2) ? 4.3f : 4.0f;
			AddDepthSpritePropObj(Level, Assets, FString::Printf(TEXT("Villa_NearTree_%d"), i + 1), TreeSpr, X, Y, ZG, Scale, 7, 7.5f, NearTint, 0.64f);
		}

		// Midground Rolling Woodland Line (X=2840..3080) using country-platform oak trees & pines for deep countryside parallax!
		for (int32 i = 0; i < 16; ++i)
		{
			const float Y = -3200.0f + i * 480.0f;
			const float ZG = VillaGroundZ(Y) - 10.0f;
			UPaperSprite* Spr = (i % 2 == 0) ? Assets.SprVillaCountryTree : Assets.SprVillaPine;
			const float X = 2860.0f + (i % 3) * 120.0f;
			const float Scale = (i % 2 == 0) ? 5.0f : 4.8f;
			AddDepthSpritePropObj(Level, Assets, FString::Printf(TEXT("Villa_MidWood_%d"), i + 1), Spr, X, Y, ZG, Scale, 5, 8.0f, MidWoodTint, 0.62f);
		}

		// Cozy 3D Extruded Bushes nestled around cottage foundations & village path
		const float BushYs[] = { -2220.0f, -1760.0f, -1440.0f, -620.0f, -260.0f, 310.0f, 1040.0f, 1360.0f, 1740.0f, 2320.0f, 2660.0f, 3060.0f, 3440.0f };
		for (int32 i = 0; i < UE_ARRAY_COUNT(BushYs); ++i)
		{
			const float Y = BushYs[i];
			const float ZG = VillaGroundZ(Y);
			AddDepthSpritePropObj(Level, Assets, FString::Printf(TEXT("Villa_Bush_%d"), i + 1), Assets.SprVillaBush,
				2030.0f + (i % 2) * 45.0f, Y, ZG, 2.2f + (i % 3) * 0.25f, 5, 6.0f, NearTint, 0.68f);
		}

		// Pixel-Art Grass Tufts & Country Roadside Grass Trim along Slab Rear Rim (zero collision, lush silhouette!)
		struct FSlabRange { float Y0; float Y1; float Z; };
		const FSlabRange VillaSlabs[] = {
			{ -3100.0f, -1090.0f, 0.0f },
			{ -790.0f, 380.0f, 40.0f },
			{ 920.0f, 1910.0f, 20.0f },
			{ 2230.0f, 4100.0f, 60.0f }
		};
		int32 TuftCounter = 0;
		for (const FSlabRange& S : VillaSlabs)
		{
			for (float Y = S.Y0; Y <= S.Y1; Y += 190.0f)
			{
				UPaperSprite* Tuft = (TuftCounter % 2 == 0) ? Assets.SprVillaGrassTuftTall : Assets.SprVillaGrassTuftShort;
				AddFlatTrimSprite(Level, FString::Printf(TEXT("Villa_GrassTuft_%d"), ++TuftCounter), Tuft,
					2045.0f, Y, S.Z, 3.0f, FLinearColor(0.92f, 0.98f, 0.90f, 1.0f), -2.0f);
			}
			// Country-platform lush grass strip accent along back edge
			for (float Y = S.Y0 + 180.0f; Y <= S.Y1 - 180.0f; Y += 420.0f)
			{
				AddFlatTrimSprite(Level, FString::Printf(TEXT("Villa_RoadHedge_%d"), ++TuftCounter), Assets.SprVillaGrassStrip,
					2095.0f, Y, S.Z, 2.2f, FLinearColor(0.88f, 0.95f, 0.88f, 1.0f), -70.0f);
			}
		}

		// Subtle low foreground framing bushes strictly away from hazards/gaps
		AddDepthSpritePropObj(Level, Assets, TEXT("Villa_FG_Bush1"), Assets.SprVillaBush, 1540.0f, -1200.0f, 0.0f, 1.7f, 4, 5.5f, FLinearColor(0.42f, 0.50f, 0.44f, 1.0f), 0.72f, -12.0f);
		AddDepthSpritePropObj(Level, Assets, TEXT("Villa_FG_Bush2"), Assets.SprVillaBush, 1540.0f, 1850.0f, 20.0f, 1.7f, 4, 5.5f, FLinearColor(0.42f, 0.50f, 0.44f, 1.0f), 0.72f, -12.0f);

		// Warm Village Cottage Lantern Glows
		AddPointLight(Level, TEXT("Villa_Lamp1"), FVector(1940.0f, -1600.0f, 130.0f), FLinearColor(1.0f, 0.82f, 0.48f), 6200.0f, 520.0f);
		AddPointLight(Level, TEXT("Villa_Lamp2"), FVector(1940.0f, -430.0f, 170.0f), FLinearColor(1.0f, 0.82f, 0.48f), 6200.0f, 520.0f);
		AddPointLight(Level, TEXT("Villa_Lamp3"), FVector(1940.0f, 1180.0f, 180.0f), FLinearColor(1.0f, 0.82f, 0.48f), 6200.0f, 520.0f);
		AddPointLight(Level, TEXT("Villa_Lamp4"), FVector(1940.0f, 2480.0f, 190.0f), FLinearColor(1.0f, 0.82f, 0.48f), 6200.0f, 520.0f);

		return SaveLevelMap(Pkg, World, MapPath);
	}

	// =========================================================================
	// LEVEL 2: 2-burgo — Moonlit Gothic Night Town
	// (6-Layer Night Town Parallax + 3D Extruded Medieval Town & Streetlamps)
	// =========================================================================
	bool BuildBurgoMap(const FLevelAssets& Assets)
	{
		const FString MapPath = TEXT("/Game/LEVELS/2-burgo");
		UPackage* Pkg = LoadPackage(nullptr, *MapPath, LOAD_None);
		UWorld* World = Pkg ? UWorld::FindWorldInPackage(Pkg) : nullptr;
		if (!World || !World->PersistentLevel) return false;
		ULevel* Level = World->PersistentLevel;

		ClearLevelForRebuild(World, Level);
		if (AWorldSettings* WS = World->GetWorldSettings())
		{
			WS->KillZ = -1500.0f;
		}

		const float PlayMinY = -2280.0f;
		const float PlayMaxY = 3880.0f;

		// Moonlit Nocturnal Gothic Atmosphere (cool slate moonlight + subtle dark navy haze so Night Town stays crisp)
		AddAtmosphere(Level, FRotator(-28.0f, -38.0f, 0.0f), FLinearColor(0.66f, 0.80f, 0.98f), 1.85f,
			FLinearColor(0.28f, 0.40f, 0.54f), 1.15f, FLinearColor(0.015f, 0.028f, 0.038f), 0.00016f, 0.50f, 0.28f);

		// 6-Layer Authentic Pixel-Art Night Town Parallax Stack!
		AddWorldBackdropPlane(Level, Assets, TEXT("Burgo_BG_Sky"), Assets.MatBurgoSky, 5300.0f, -7000.0f, 9200.0f, -1200.0f, 3400.0f);
		AddWorldBackdropPlane(Level, Assets, TEXT("Burgo_BG_Clouds"), Assets.MatBurgoClouds, 4900.0f, -6800.0f, 9000.0f, -800.0f, 3000.0f);
		AddWorldBackdropPlane(Level, Assets, TEXT("Burgo_BG_Mountains"), Assets.MatBurgoMtns, 4350.0f, -6400.0f, 8600.0f, -900.0f, 2200.0f);
		AddWorldBackdropPlane(Level, Assets, TEXT("Burgo_BG_Forest"), Assets.MatBurgoForest, 3750.0f, -6000.0f, 8200.0f, -600.0f, 1100.0f);
		AddWorldBackdropPlane(Level, Assets, TEXT("Burgo_BG_FarBuildings"), Assets.MatBurgoFarBldgs, 3250.0f, -5600.0f, 7800.0f, -500.0f, 1000.0f);
		AddWorldBackdropPlane(Level, Assets, TEXT("Burgo_BG_TownRow"), Assets.MatBurgoTown, 2760.0f, -5200.0f, 7400.0f, -450.0f, 920.0f);

		// --- PLAYABLE GEOMETRY (100% UNCHANGED LAYOUT, CRISP PIXEL-ART COBBLE & STONE!) ---
		AddGroundSlab(Level, Assets, TEXT("Burgo_Slab1"), -3850.0f, -950.0f, 0.0f, Assets.MatBurgoStone, Assets.MatBurgoCobble);
		AddGroundSlab(Level, Assets, TEXT("Burgo_Slab2"), -710.0f, 450.0f, 60.0f, Assets.MatBurgoStone, Assets.MatBurgoCobble);
		AddGroundSlab(Level, Assets, TEXT("Burgo_Slab3"), 950.0f, 2050.0f, 20.0f, Assets.MatBurgoStone, Assets.MatBurgoCobble);
		AddGroundSlab(Level, Assets, TEXT("Burgo_Slab4"), 2380.0f, 5350.0f, 80.0f, Assets.MatBurgoStone, Assets.MatBurgoCobble);

		AddInvisibleBounds(Level, Assets, PlayMinY, PlayMaxY);

		AddFloatingPlatform(Level, Assets, TEXT("Burgo_Plat1"), -1720.0f, -1350.0f, 155.0f, Assets.MatBurgoStone);
		AddFloatingPlatform(Level, Assets, TEXT("Burgo_Plat2"), -420.0f, 60.0f, 235.0f, Assets.MatBurgoStone);
		AddFloatingPlatform(Level, Assets, TEXT("Burgo_RoofSecret"), 100.0f, 420.0f, 430.0f, Assets.MatBurgoCobble);
		AddFloatingPlatform(Level, Assets, TEXT("Burgo_Plat3"), 1320.0f, 1740.0f, 195.0f, Assets.MatBurgoStone);
		AddFloatingPlatform(Level, Assets, TEXT("Burgo_BridgeHigh"), 2680.0f, 3120.0f, 245.0f, Assets.MatBurgoStone);

		// --- INTERACTIVE GAMEPLAY ACTORS (100% UNCHANGED) ---
		AddPlayerWithBounds(Level, Assets, -2120.0f, 88.0f, PlayMinY, PlayMaxY);

		AddChest(Level, TEXT("Burgo_Chest1"), -1840.0f, 0.0f, 3, false);
		AddHazard(Level, TEXT("Burgo_Spike1"), -1280.0f, 0.0f);
		AddBouncePad(Level, TEXT("Burgo_Bounce1"), -180.0f, 235.0f, 1340.0f);
		AddChest(Level, TEXT("Burgo_SecretChest"), 260.0f, 430.0f, 4, true);
		AddHazard(Level, TEXT("Burgo_Spike2"), 120.0f, 60.0f);
		AddMovingPlatform(Level, Assets, TEXT("Burgo_Ferry1"), 520.0f, 65.0f, FVector(0.0f, 360.0f, 0.0f), 1.30f, 0.0f, Assets.MatBurgoCobble, 2.5f);
		AddCheckpoint(Level, Assets, TEXT("Burgo_Checkpoint"), 1040.0f, 20.0f);
		AddHazard(Level, TEXT("Burgo_Spike3"), 1500.0f, 20.0f);
		AddChest(Level, TEXT("Burgo_Chest2"), 1880.0f, 20.0f, 3, true);
		AddMovingPlatform(Level, Assets, TEXT("Burgo_Elevator"), 2160.0f, 50.0f, FVector(0.0f, 140.0f, 145.0f), 1.40f, 1.0f, Assets.MatBurgoStone, 2.4f);
		AddHazard(Level, TEXT("Burgo_Spike4"), 2720.0f, 80.0f);
		AddBouncePad(Level, TEXT("Burgo_Bounce2"), 2520.0f, 80.0f, 1260.0f);
		AddChest(Level, TEXT("Burgo_Chest3"), 2900.0f, 245.0f, 4, false);
		AddGate(Level, Assets, TEXT("portao_para_castelo"), 3700.0f, 80.0f, FName(TEXT("3-castelo")), false);

		AddCoinArc(Level, Assets, TEXT("Burgo_Chasm1Coins"), -940.0f, -710.0f, 95.0f, 210.0f, 3);
		AddCoinArc(Level, Assets, TEXT("Burgo_FerryCoins"), 520.0f, 880.0f, 140.0f, 255.0f, 3);
		AddCoinArc(Level, Assets, TEXT("Burgo_HighCoins"), 2720.0f, 3080.0f, 295.0f, 345.0f, 4);
		AddCoin(Level, Assets, TEXT("Burgo_P1Coin1"), -1580.0f, 205.0f);
		AddCoin(Level, Assets, TEXT("Burgo_P1Coin2"), -1450.0f, 205.0f);
		AddCoin(Level, Assets, TEXT("Burgo_P3Coin1"), 1480.0f, 245.0f);
		AddCoin(Level, Assets, TEXT("Burgo_P3Coin2"), 1620.0f, 245.0f);

		AddEnemy(Level, Assets, TEXT("esqueleto_burgo_1"), -1450.0f, 52.0f, Assets.FB_Skeleton, EEnemyArchetype::Skeleton, false, 200.0f, 220.0f, 1);
		AddEnemy(Level, Assets, TEXT("morcego_burgo_1"), -1050.0f, 260.0f, Assets.FB_Bat, EEnemyArchetype::Bat, true, 240.0f, 260.0f, 1);
		AddEnemy(Level, Assets, TEXT("hellhound_burgo_1"), -440.0f, 112.0f, Assets.FB_Hellhound, EEnemyArchetype::Hellhound, false, 275.0f, 260.0f, 2, true);
		AddEnemy(Level, Assets, TEXT("morcego_burgo_2"), -80.0f, 305.0f, Assets.FB_Bat, EEnemyArchetype::Bat, true, 250.0f, 280.0f, 1);
		AddEnemy(Level, Assets, TEXT("esqueleto_burgo_2"), 150.0f, 287.0f, Assets.FB_Skeleton, EEnemyArchetype::Skeleton, false, 205.0f, 180.0f, 2);
		AddEnemy(Level, Assets, TEXT("hellhound_burgo_2"), 1340.0f, 72.0f, Assets.FB_Hellhound, EEnemyArchetype::Hellhound, false, 290.0f, 280.0f, 2);
		AddEnemy(Level, Assets, TEXT("morcego_burgo_3"), 1650.0f, 285.0f, Assets.FB_Bat, EEnemyArchetype::Bat, true, 260.0f, 270.0f, 2);
		AddEnemy(Level, Assets, TEXT("esqueleto_burgo_3"), 1520.0f, 247.0f, Assets.FB_Skeleton, EEnemyArchetype::Skeleton, false, 210.0f, 180.0f, 2);
		AddEnemy(Level, Assets, TEXT("hellhound_burgo_3"), 2850.0f, 132.0f, Assets.FB_Hellhound, EEnemyArchetype::Hellhound, false, 300.0f, 260.0f, 2, true);
		AddEnemy(Level, Assets, TEXT("morcego_burgo_4"), 3150.0f, 310.0f, Assets.FB_Bat, EEnemyArchetype::Bat, true, 265.0f, 250.0f, 2);
		AddEnemy(Level, Assets, TEXT("ogro_burgo_gate"), 3380.0f, 146.0f, Assets.FB_Ogre, EEnemyArchetype::Ogre, false, 185.0f, 210.0f, 3);

		// --- OVERHAULED 2.5D EXTRUDED TOWN MISE-EN-SCENE (ASpriteDepthActor / sprite_depth_bp) ---
		const FLinearColor NightHouseTint(0.84f, 0.88f, 0.96f, 1.0f);
		const FLinearColor NightBackTint(0.66f, 0.74f, 0.84f, 1.0f);

		AddDepthSpritePropPath(Level, Assets, TEXT("Burgo_LeftGate"), TEXT("/Game/ASSETS/Textures/brick-column_Sprite.brick-column_Sprite"), 1920.0f, -2420.0f, 0.0f, 3.8f, 8, 7.5f, NightHouseTint, 0.62f);
		AddDepthSpritePropPath(Level, Assets, TEXT("Burgo_Tavern"), TEXT("/Game/ASSETS/Textures/tavern-house_Sprite.tavern-house_Sprite"), 2150.0f, -1550.0f, 0.0f, 4.0f, 11, 8.5f, NightHouseTint, 0.62f);
		AddDepthSpritePropObj(Level, Assets, TEXT("Burgo_Cottage_1"), Assets.SprVillaHouse, 2380.0f, -1120.0f, 0.0f, 3.6f, 9, 8.0f, NightBackTint, 0.60f);
		AddDepthSpritePropPath(Level, Assets, TEXT("Burgo_Brick_1"), TEXT("/Game/ASSETS/Textures/brick-house_Sprite.brick-house_Sprite"), 2160.0f, -200.0f, 60.0f, 4.0f, 11, 8.5f, NightHouseTint, 0.62f);
		AddDepthSpritePropPath(Level, Assets, TEXT("Burgo_House1"), TEXT("/Game/ASSETS/Textures/burgo-house_Sprite.burgo-house_Sprite"), 2150.0f, 1450.0f, 20.0f, 4.0f, 11, 8.5f, NightHouseTint, 0.62f);
		AddDepthSpritePropObj(Level, Assets, TEXT("Burgo_Cottage_2"), Assets.SprVillaWoodenHouse, 2380.0f, 1860.0f, 20.0f, 3.6f, 9, 8.0f, NightBackTint, 0.60f);
		AddDepthSpritePropPath(Level, Assets, TEXT("Burgo_House2"), TEXT("/Game/ASSETS/Textures/brick-house_Sprite.brick-house_Sprite"), 2170.0f, 2950.0f, 80.0f, 4.1f, 11, 8.5f, NightHouseTint, 0.62f);
		AddDepthSpritePropPath(Level, Assets, TEXT("Burgo_Tavern_End"), TEXT("/Game/ASSETS/Textures/tavern-house_Sprite.tavern-house_Sprite"), 2260.0f, 3440.0f, 80.0f, 3.8f, 10, 8.0f, NightBackTint, 0.60f);

		// Looming Castle Keep & Tower foreshadowing Level 3 on the far right
		AddDepthSpritePropPath(Level, Assets, TEXT("Burgo_FarKeep"), TEXT("/Game/ASSETS/Textures/castle-keep_Sprite.castle-keep_Sprite"),
			2560.0f, 4200.0f, 80.0f, 5.4f, 10, 9.0f, FLinearColor(0.62f, 0.68f, 0.82f, 1.0f), 0.56f);
		AddDepthSpritePropPath(Level, Assets, TEXT("Burgo_FarTower"), TEXT("/Game/ASSETS/Textures/castle-tower_Sprite.castle-tower_Sprite"),
			2480.0f, 4680.0f, 80.0f, 4.8f, 9, 8.5f, FLinearColor(0.62f, 0.68f, 0.82f, 1.0f), 0.56f);

		// 3D Extruded Streetlamps + Warm Amber Streetlight Pools
		const float LampYs[] = { -1950.0f, -1100.0f, -450.0f, 280.0f, 1180.0f, 1850.0f, 2600.0f, 3380.0f };
		for (int32 i = 0; i < UE_ARRAY_COUNT(LampYs); ++i)
		{
			const float ZGround = (LampYs[i] < -950.0f) ? 0.0f : (LampYs[i] < 450.0f) ? 60.0f : (LampYs[i] < 2050.0f) ? 20.0f : 80.0f;
			AddDepthSpritePropPath(Level, Assets, FString::Printf(TEXT("Burgo_Lamp_%d"), i + 1), TEXT("/Game/ASSETS/Textures/street-lamp_Sprite.street-lamp_Sprite"),
				1930.0f, LampYs[i], ZGround, 2.8f, 5, 5.0f, FLinearColor::White, 0.70f);
			AddPointLight(Level, FString::Printf(TEXT("Burgo_WarmLight_%d"), i + 1), FVector(1780.0f, LampYs[i], ZGround + 165.0f),
				FLinearColor(1.0f, 0.68f, 0.30f), 8600.0f, 580.0f);
		}

		// 3D Extruded Gothic Cypresses & Pines along the night street
		AddDepthSpritePropPath(Level, Assets, TEXT("Burgo_Cypress1"), TEXT("/Game/ASSETS/Textures/burgo-cypress_Sprite.burgo-cypress_Sprite"), 2380.0f, -2060.0f, 0.0f, 4.3f, 7, 7.5f, NightBackTint, 0.60f);
		AddDepthSpritePropPath(Level, Assets, TEXT("Burgo_Cypress2"), TEXT("/Game/ASSETS/Textures/burgo-cypress_Sprite.burgo-cypress_Sprite"), 2400.0f, -760.0f, 0.0f, 4.2f, 7, 7.5f, NightBackTint, 0.60f);
		AddDepthSpritePropPath(Level, Assets, TEXT("Burgo_Tree1"), TEXT("/Game/ASSETS/Textures/burgo-tree_Sprite.burgo-tree_Sprite"), 2440.0f, 820.0f, 20.0f, 4.2f, 7, 7.5f, NightBackTint, 0.60f);
		AddDepthSpritePropPath(Level, Assets, TEXT("Burgo_Cypress3"), TEXT("/Game/ASSETS/Textures/burgo-cypress_Sprite.burgo-cypress_Sprite"), 2400.0f, 2250.0f, 20.0f, 4.4f, 7, 7.5f, NightBackTint, 0.60f);
		AddDepthSpritePropPath(Level, Assets, TEXT("Burgo_Cypress4"), TEXT("/Game/ASSETS/Textures/burgo-cypress_Sprite.burgo-cypress_Sprite"), 2380.0f, 3880.0f, 80.0f, 4.3f, 7, 7.5f, NightBackTint, 0.60f);

		return SaveLevelMap(Pkg, World, MapPath);
	}

	// =========================================================================
	// LEVEL 3: 3-castelo — Old Dark Castle Dungeon Interior
	// (Old Dark Castle Seamless Interior Wall + Vaulted Stone Ceiling
	//  + Curated Gothic Castle 3D Alcoves, Pillars & Slim Torch Plinths)
	// =========================================================================
	bool BuildCasteloMap(const FLevelAssets& Assets)
	{
		const FString MapPath = TEXT("/Game/LEVELS/3-castelo");
		UPackage* Pkg = LoadPackage(nullptr, *MapPath, LOAD_None);
		UWorld* World = Pkg ? UWorld::FindWorldInPackage(Pkg) : nullptr;
		if (!World || !World->PersistentLevel) return false;
		ULevel* Level = World->PersistentLevel;

		ClearLevelForRebuild(World, Level);
		if (AWorldSettings* WS = World->GetWorldSettings())
		{
			WS->KillZ = -1500.0f;
		}

		const float PlayMinY = -2280.0f;
		const float PlayMaxY = 4780.0f;

		// Crisp Dark Gothic Interior Atmosphere:
		// Front-angled moonlit slate DirectionalLight illuminates slab bricks clearly; near-zero dark slate fog prevents cyan blowout!
		AddAtmosphere(Level, FRotator(-30.0f, -18.0f, 0.0f), FLinearColor(0.76f, 0.88f, 0.94f), 2.20f,
			FLinearColor(0.24f, 0.36f, 0.40f), 1.25f, FLinearColor(0.005f, 0.012f, 0.015f), 0.00012f, 0.45f, 0.28f);

		// Deep Enclosed Castle Abyss Backing + Seamless Old Dark Castle Interior Wall spanning full height (zero cyan gaps above/below!)
		AddWorldBackdropPlane(Level, Assets, TEXT("Castelo_BG_Abyss"), Assets.MatCastleAbyssBack, 4300.0f, -7500.0f, 10500.0f, -2600.0f, 3200.0f);
		AddWorldBackdropPlane(Level, Assets, TEXT("Castelo_BG_OldDarkInterior"), Assets.MatCastleInterior, 3380.0f, -7200.0f, 10200.0f, -2400.0f, 2800.0f);

		// Vaulted Dark Stone Dungeon Ceiling Beam overhead (no shadow casting so DirectionalLight illuminates masonry cleanly!)
		if (AStaticMeshActor* Ceil = AddPlatformBox(Level, Assets, TEXT("Castelo_VaultCeiling"), -5000.0f, 7600.0f, 1520.0f, 440.0f, 2200.0f, 2480.0f, Assets.MatCastleStone, false))
		{
			if (Ceil->GetStaticMeshComponent()) Ceil->GetStaticMeshComponent()->SetCastShadow(false);
		}
		// Deep obsidian abyss floor far beneath KillZ so editor/chasm downward views NEVER show void or cyan fog
		if (AStaticMeshActor* AbyssFloor = AddPlatformBox(Level, Assets, TEXT("Castelo_AbyssFloor"), -8000.0f, 11000.0f, -1800.0f, 120.0f, 14000.0f, 1800.0f, Assets.MatCastleAbyssBack, false))
		{
			if (AbyssFloor->GetStaticMeshComponent()) AbyssFloor->GetStaticMeshComponent()->SetCastShadow(false);
		}

		// --- PLAYABLE GEOMETRY (100% UNCHANGED LAYOUT, READABLE CHISELED CASTLE BRICKWORK & MOSSY FLAGSTONE!) ---
		AddGroundSlab(Level, Assets, TEXT("Castelo_Slab1"), -3850.0f, -1050.0f, 0.0f, Assets.MatCastleStone, Assets.MatCastleFloor);
		AddGroundSlab(Level, Assets, TEXT("Castelo_Slab2"), -780.0f, 120.0f, 60.0f, Assets.MatCastleStone, Assets.MatCastleFloor);
		AddGroundSlab(Level, Assets, TEXT("Castelo_Slab3"), 620.0f, 1620.0f, 40.0f, Assets.MatCastleStone, Assets.MatCastleFloor);
		AddGroundSlab(Level, Assets, TEXT("Castelo_Slab4"), 2150.0f, 2900.0f, 90.0f, Assets.MatCastleStone, Assets.MatCastleFloor);
		AddGroundSlab(Level, Assets, TEXT("Castelo_ThroneHall"), 3180.0f, 5850.0f, 120.0f, Assets.MatCastleStone, Assets.MatCastleFloor);

		AddInvisibleBounds(Level, Assets, PlayMinY, PlayMaxY);

		AddFloatingPlatform(Level, Assets, TEXT("Castelo_Gallery1"), -1720.0f, -1350.0f, 165.0f, Assets.MatCastleGoldPlat);
		AddFloatingPlatform(Level, Assets, TEXT("Castelo_Gallery2"), -480.0f, -80.0f, 240.0f, Assets.MatCastleGoldPlat);
		AddFloatingPlatform(Level, Assets, TEXT("Castelo_Gallery3"), 950.0f, 1340.0f, 225.0f, Assets.MatCastleGoldPlat);
		AddFloatingPlatform(Level, Assets, TEXT("Castelo_VaultSecret"), 1020.0f, 1280.0f, 435.0f, Assets.MatCastleGoldPlat);
		AddFloatingPlatform(Level, Assets, TEXT("Castelo_ThroneGal1"), 3360.0f, 3680.0f, 290.0f, Assets.MatCastleGoldPlat);
		AddFloatingPlatform(Level, Assets, TEXT("Castelo_ThroneGal2"), 3780.0f, 4080.0f, 290.0f, Assets.MatCastleGoldPlat);

		// --- INTERACTIVE GAMEPLAY ACTORS (100% UNCHANGED) ---
		AddPlayerWithBounds(Level, Assets, -2120.0f, 88.0f, PlayMinY, PlayMaxY);

		AddChest(Level, TEXT("Castelo_Chest1"), -1820.0f, 0.0f, 3, false);
		AddHazard(Level, TEXT("Castelo_Spike1"), -1320.0f, 0.0f);
		AddHazard(Level, TEXT("Castelo_Spike2"), -460.0f, 60.0f);
		AddMovingPlatform(Level, Assets, TEXT("Castelo_Lift1"), 170.0f, 60.0f, FVector(0.0f, 380.0f, 0.0f), 1.40f, 0.0f, Assets.MatCastleGoldPlat, 2.4f);
		AddCheckpoint(Level, Assets, TEXT("Castelo_Checkpoint1"), 720.0f, 40.0f);
		AddBouncePad(Level, TEXT("Castelo_Bounce1"), 1140.0f, 225.0f, 1360.0f);
		AddChest(Level, TEXT("Castelo_SecretChest"), 1150.0f, 435.0f, 5, true);
		AddHazard(Level, TEXT("Castelo_Spike3"), 1380.0f, 40.0f);
		AddMovingPlatform(Level, Assets, TEXT("Castelo_Twin1"), 1690.0f, 65.0f, FVector(0.0f, 150.0f, 85.0f), 1.55f, 0.0f, Assets.MatCastleGoldPlat, 2.2f);
		AddMovingPlatform(Level, Assets, TEXT("Castelo_Twin2"), 1950.0f, 110.0f, FVector(0.0f, 140.0f, -65.0f), 1.55f, 2.5f, Assets.MatCastleGoldPlat, 2.2f);
		AddCheckpoint(Level, Assets, TEXT("Castelo_Checkpoint2"), 2260.0f, 90.0f);
		AddChest(Level, TEXT("Castelo_Chest2"), 2720.0f, 90.0f, 4, true);
		AddHazard(Level, TEXT("Castelo_Spike4"), 2560.0f, 90.0f);
		AddBouncePad(Level, TEXT("Castelo_Bounce2"), 2860.0f, 90.0f, 1280.0f);
		AddHazard(Level, TEXT("Castelo_Spike5"), 3480.0f, 120.0f);
		AddHazard(Level, TEXT("Castelo_Spike6"), 3940.0f, 120.0f);
		AddChest(Level, TEXT("Castelo_ThroneChest"), 3520.0f, 290.0f, 4, false);
		AddGate(Level, Assets, TEXT("portao_vitoria_castelo"), 4572.0f, 120.0f, FName(TEXT("1-villa")), true);

		AddCoinArc(Level, Assets, TEXT("Castelo_C1"), -1040.0f, -780.0f, 90.0f, 220.0f, 3);
		AddCoinArc(Level, Assets, TEXT("Castelo_C2"), 210.0f, 540.0f, 130.0f, 250.0f, 4);
		AddCoinArc(Level, Assets, TEXT("Castelo_C3"), 2900.0f, 3180.0f, 160.0f, 300.0f, 3);
		AddCoinArc(Level, Assets, TEXT("Castelo_ThroneCoins"), 3420.0f, 4020.0f, 345.0f, 395.0f, 5);

		AddEnemy(Level, Assets, TEXT("esqueleto_castelo_1"), -1500.0f, 52.0f, Assets.FB_Skeleton, EEnemyArchetype::Skeleton, false, 240.0f, 210.0f, 2);
		AddEnemy(Level, Assets, TEXT("morcego_castelo_1"), -920.0f, 265.0f, Assets.FB_Bat, EEnemyArchetype::Bat, true, 285.0f, 250.0f, 2);
		AddEnemy(Level, Assets, TEXT("hellhound_castelo_1"), -260.0f, 112.0f, Assets.FB_Hellhound, EEnemyArchetype::Hellhound, false, 315.0f, 260.0f, 2, true);
		AddEnemy(Level, Assets, TEXT("esqueleto_castelo_2"), -280.0f, 292.0f, Assets.FB_Skeleton, EEnemyArchetype::Skeleton, false, 240.0f, 170.0f, 2);
		AddEnemy(Level, Assets, TEXT("ogro_castelo_1"), 1020.0f, 106.0f, Assets.FB_Ogre, EEnemyArchetype::Ogre, false, 195.0f, 220.0f, 3);
		AddEnemy(Level, Assets, TEXT("morcego_castelo_2"), 880.0f, 290.0f, Assets.FB_Bat, EEnemyArchetype::Bat, true, 300.0f, 260.0f, 2);
		AddEnemy(Level, Assets, TEXT("hellhound_castelo_2"), 1150.0f, 277.0f, Assets.FB_Hellhound, EEnemyArchetype::Hellhound, false, 295.0f, 170.0f, 2);
		AddEnemy(Level, Assets, TEXT("morcego_castelo_3"), 1850.0f, 310.0f, Assets.FB_Bat, EEnemyArchetype::Bat, true, 310.0f, 250.0f, 2);
		AddEnemy(Level, Assets, TEXT("hellhound_castelo_3"), 2520.0f, 142.0f, Assets.FB_Hellhound, EEnemyArchetype::Hellhound, false, 330.0f, 240.0f, 2, true);
		AddEnemy(Level, Assets, TEXT("esqueleto_castelo_3"), 2680.0f, 142.0f, Assets.FB_Skeleton, EEnemyArchetype::Skeleton, false, 260.0f, 180.0f, 2);
		AddEnemy(Level, Assets, TEXT("ogro_trono_1"), 3550.0f, 186.0f, Assets.FB_Ogre, EEnemyArchetype::Ogre, false, 210.0f, 240.0f, 4);
		AddEnemy(Level, Assets, TEXT("morcego_trono_1"), 3620.0f, 360.0f, Assets.FB_Bat, EEnemyArchetype::Bat, true, 320.0f, 260.0f, 2);
		AddEnemy(Level, Assets, TEXT("ogro_trono_2"), 3960.0f, 186.0f, Assets.FB_Ogre, EEnemyArchetype::Ogre, false, 220.0f, 220.0f, 4, true);
		AddEnemy(Level, Assets, TEXT("morcego_trono_2"), 4040.0f, 360.0f, Assets.FB_Bat, EEnemyArchetype::Bat, true, 325.0f, 250.0f, 2);

		// --- OVERHAULED, UNCLUTTERED 2.5D CASTLE DUNGEON ARCHITECTURE (ASpriteDepthActor / sprite_depth_bp) ---
		auto CastleGroundZ = [](float Y) -> float
		{
			if (Y < -950.0f) return 0.0f;
			if (Y < 350.0f) return 60.0f;
			if (Y < 1850.0f) return 40.0f;
			if (Y < 3020.0f) return 90.0f;
			return 120.0f;
		};

		const FLinearColor NearStoneTint(1.05f, 1.10f, 1.06f, 1.0f);
		const FLinearColor GothicAlcoveTint(1.26f, 1.34f, 1.32f, 1.0f);

		// CURATED FOCAL SETPIECES (1-2 iconic spaced landmarks per chamber so stained-glass hall shines cleanly behind!)
		// Chamber 1: Entrance Hall (Y=-2120..-1100, Z=0)
		AddDepthSpritePropObj(Level, Assets, TEXT("Castelo_EntranceDoor"), Assets.SprCastlePropDungeonDoor, 2160.0f, -2120.0f, 0.0f, 3.6f, 8, 7.5f, NearStoneTint, 0.62f);
		AddDepthSpritePropObj(Level, Assets, TEXT("Castelo_GrandStairs_1"), Assets.SprCastleModStaircase, 2580.0f, -1560.0f, 0.0f, 3.4f, 6, 7.5f, GothicAlcoveTint, 0.58f);
		AddDepthSpritePropObj(Level, Assets, TEXT("Castelo_CryptArch_1"), Assets.SprCastlePropCryptArch, 2180.0f, -1200.0f, 0.0f, 3.0f, 8, 7.5f, NearStoneTint, 0.62f);

		// Chamber 2: Dungeon Cells (Y=-780..120, Z=60)
		AddDepthSpritePropObj(Level, Assets, TEXT("Castelo_JailCell_1"), Assets.SprCastleModJailBars, 2320.0f, -560.0f, 60.0f, 4.0f, 7, 7.5f, GothicAlcoveTint, 0.58f);
		AddDepthSpritePropObj(Level, Assets, TEXT("Castelo_CandleNiche_1"), Assets.SprCastleModCandles, 2520.0f, -120.0f, 60.0f, 3.5f, 6, 7.5f, GothicAlcoveTint, 0.60f);

		// Chamber 3: Gargoyle Nave (Y=620..1620, Z=40)
		AddDepthSpritePropObj(Level, Assets, TEXT("Castelo_DungeonDoor_2"), Assets.SprCastlePropDungeonDoor, 2160.0f, 760.0f, 40.0f, 3.5f, 8, 7.5f, NearStoneTint, 0.62f);
		AddDepthSpritePropObj(Level, Assets, TEXT("Castelo_GargoyleShrine"), Assets.SprCastleModGargoyle, 2480.0f, 1140.0f, 40.0f, 3.8f, 7, 7.5f, GothicAlcoveTint, 0.58f);
		AddDepthSpritePropObj(Level, Assets, TEXT("Castelo_StoneArch_1"), Assets.SprCastleModStoneArch, 2280.0f, 1490.0f, 40.0f, 4.0f, 7, 7.5f, GothicAlcoveTint, 0.58f);

		// Chamber 4: Upper Crypt (Y=2150..2900, Z=90)
		AddDepthSpritePropObj(Level, Assets, TEXT("Castelo_GrandStairs_2"), Assets.SprCastleModStaircase, 2560.0f, 2460.0f, 90.0f, 3.4f, 6, 7.5f, GothicAlcoveTint, 0.58f);
		AddDepthSpritePropObj(Level, Assets, TEXT("Castelo_JailCell_2"), Assets.SprCastleModJailBars, 2280.0f, 2790.0f, 90.0f, 3.8f, 7, 7.5f, GothicAlcoveTint, 0.58f);

		// Chamber 5: Throne Hall (Y=3180..4600, Z=120) — Symmetrical Gargoyles + Monumental Skull Monolith Altar!
		AddDepthSpritePropObj(Level, Assets, TEXT("Castelo_Throne_GargL"), Assets.SprCastleModGargoyle, 2540.0f, 3380.0f, 120.0f, 3.8f, 6, 7.5f, GothicAlcoveTint, 0.58f);
		AddDepthSpritePropObj(Level, Assets, TEXT("Castelo_Throne_SkullAltar"), Assets.SprCastleModSkullAltar, 2400.0f, 3780.0f, 120.0f, 4.2f, 8, 8.0f, FLinearColor(1.36f, 1.42f, 1.38f, 1.0f), 0.58f);
		AddDepthSpritePropObj(Level, Assets, TEXT("Castelo_Throne_GargR"), Assets.SprCastleModGargoyle, 2540.0f, 4160.0f, 120.0f, 3.8f, 6, 7.5f, GothicAlcoveTint, 0.58f);
		AddDepthSpritePropObj(Level, Assets, TEXT("Castelo_Throne_WindowR"), Assets.SprCastleModWindow, 2580.0f, 4560.0f, 120.0f, 3.8f, 6, 7.5f, GothicAlcoveTint, 0.60f);

		// STRUCTURAL STONE COLONNADE framing slab boundaries (clean vertical rhythm, zero view blockage!)
		const float PillarYs[] = { -2380.0f, -1080.0f, -760.0f, 100.0f, 640.0f, 1600.0f, 2170.0f, 2880.0f, 3200.0f, 4440.0f };
		for (int32 i = 0; i < UE_ARRAY_COUNT(PillarYs); ++i)
		{
			const float Py = PillarYs[i];
			const float PZ = CastleGroundZ(Py);
			UPaperSprite* ColSpr = (i % 2 == 0) ? Assets.SprCastlePropGothicPillar : Assets.SprCastlePropMossColumn;
			const float Scale = (i % 2 == 0) ? 4.4f : 3.8f;
			AddDepthSpritePropObj(Level, Assets, FString::Printf(TEXT("Castelo_Column_%d"), i + 1), ColSpr,
				2080.0f, Py, PZ, Scale, 9, 7.5f, NearStoneTint, 0.58f);
		}

		// SLIM GOTHIC TORCH PLINTHS (clean 53x140cm gothic fire pedestals, ZERO oversized monster faces!) + Warm Amber Torchlight Pools
		const float TorchYs[] = { -1960.0f, -1280.0f, -340.0f, 920.0f, 1400.0f, 2360.0f, 3300.0f, 3780.0f, 4180.0f };
		for (int32 i = 0; i < UE_ARRAY_COUNT(TorchYs); ++i)
		{
			const float ZGround = CastleGroundZ(TorchYs[i]);
			AddDepthSpritePropObj(Level, Assets, FString::Printf(TEXT("Castelo_TorchPlinth_%d"), i + 1), Assets.SprCastleTorchPlinth,
				2010.0f, TorchYs[i], ZGround, 1.65f, 5, 5.5f, FLinearColor(0.96f, 0.94f, 0.90f, 1.0f), 0.66f);
			AddPointLight(Level, FString::Printf(TEXT("Castelo_TorchLight_%d"), i + 1), FVector(1800.0f, TorchYs[i], ZGround + 115.0f),
				FLinearColor(1.0f, 0.62f, 0.28f), 4200.0f, 500.0f);
		}

		return SaveLevelMap(Pkg, World, MapPath);
	}
}

UProjetoBuildLevelsCommandlet::UProjetoBuildLevelsCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
}

int32 UProjetoBuildLevelsCommandlet::Main(const FString& Params)
{
	if (Params.Contains(TEXT("PatchCasteloBounds")))
	{
		const FString MapPath = TEXT("/Game/LEVELS/3-castelo");
		UPackage* Pkg = LoadPackage(nullptr, *MapPath, LOAD_None);
		UWorld* World = Pkg ? UWorld::FindWorldInPackage(Pkg) : nullptr;
		if (!World || !World->PersistentLevel)
		{
			UE_LOG(LogTemp, Error, TEXT("ProjetoBuildLevels: Failed loading %s for bounds patch"), *MapPath);
			return 1;
		}

		const float PlayMinY = -2280.0f;
		const float PlayMaxY = 4780.0f;
		bool bUpdatedRight = false;
		bool bUpdatedCeil = false;
		bool bUpdatedPlayer = false;

		for (AActor* Actor : World->PersistentLevel->Actors)
		{
			if (!IsValid(Actor)) continue;
			const FString Label = Actor->GetActorLabel();
			if (Label == TEXT("Bound_RightWall"))
			{
				if (USceneComponent* Root = Actor->GetRootComponent())
				{
					Root->SetRelativeLocation(FVector(1740.0f, PlayMaxY + 60.0f, 100.0f));
					Actor->MarkPackageDirty();
					bUpdatedRight = true;
				}
			}
			else if (Label == TEXT("Bound_Ceiling"))
			{
				if (USceneComponent* Root = Actor->GetRootComponent())
				{
					const float CeilStartY = PlayMinY - 200.0f;
					const float CeilEndY = PlayMaxY + 200.0f;
					Root->SetRelativeLocation(FVector(1740.0f, 0.5f * (CeilStartY + CeilEndY), 1120.0f));
					Root->SetRelativeScale3D(FVector(5.0f, (CeilEndY - CeilStartY) / 100.0f, 1.2f));
					Actor->MarkPackageDirty();
					bUpdatedCeil = true;
				}
			}
			else if (ARatinhoCharacter* Player = Cast<ARatinhoCharacter>(Actor))
			{
				Player->LevelMaxY = PlayMaxY - 34.0f;
				Player->CameraEdgeMarginY = 480.0f;
				Player->MarkPackageDirty();
				bUpdatedPlayer = true;
			}
		}

		if (!bUpdatedRight || !bUpdatedCeil || !bUpdatedPlayer)
		{
			UE_LOG(LogTemp, Error, TEXT("ProjetoBuildLevels: Incomplete 3-castelo bounds patch (Right=%d Ceil=%d Player=%d)"),
				bUpdatedRight ? 1 : 0, bUpdatedCeil ? 1 : 0, bUpdatedPlayer ? 1 : 0);
			return 1;
		}
		if (!SaveLevelMap(Pkg, World, MapPath))
		{
			return 1;
		}
		UE_LOG(LogTemp, Display, TEXT("ProjetoBuildLevels: Patched 3-castelo bounds cleanly (PlayMaxY=%.1f, LevelMaxY=%.1f, CameraEdgeMarginY=480.0)"),
			PlayMaxY, PlayMaxY - 34.0f);
		return 0;
	}

	FLevelAssets Assets;
	Assets.CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	Assets.PlaneMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));

	// 1. Import ALL crisp pixel-art sprites (transition door, checkpoint brazier, Villa houses/trees/bushes, Castle dungeon alcoves/props)
	Assets.SprDoorClosed = ImportPixelSprite(TEXT("TransitionDoor_Closed"), TEXT("door_closed.png"), ESpritePivotMode::Center_Center);
	Assets.SprDoorOpened = ImportPixelSprite(TEXT("TransitionDoor_Opened"), TEXT("door_opened.png"), ESpritePivotMode::Center_Center);
	Assets.SprCheckpointBrazier = ImportPixelSprite(TEXT("CheckpointBrazier"), TEXT("checkpoint_brazier.png"), ESpritePivotMode::Center_Center);
	Assets.SprCastleTorchPlinth = ImportPixelSprite(TEXT("Castle_TorchPlinth"), TEXT("castle_prop_gothic_torch_plinth.png"));
	Assets.SprCastleWallTorch = ImportPixelSprite(TEXT("Castle_WallTorch"), TEXT("castle_prop_torch.png"));

	Assets.SprVillaWoodenHouse = ImportPixelSprite(TEXT("Villa_WoodenHouse"), TEXT("villa_wooden_house.png"));
	Assets.SprVillaStrawHouse = ImportPixelSprite(TEXT("Villa_StrawHouse"), TEXT("villa_straw_house.png"));
	Assets.SprVillaPlantHouse = ImportPixelSprite(TEXT("Villa_PlantHouse"), TEXT("villa_plant_house.png"));
	Assets.SprVillaHouse = ImportPixelSprite(TEXT("Villa_House"), TEXT("villa_house.png"));
	Assets.SprVillaTreeHouse = ImportPixelSprite(TEXT("Villa_TreeHouse"), TEXT("villa_tree_house.png"));
	Assets.SprVillaTree = ImportPixelSprite(TEXT("Villa_Tree"), TEXT("villa_tree.png"));
	Assets.SprVillaPine = ImportPixelSprite(TEXT("Villa_Pine"), TEXT("villa_pine.png"));
	Assets.SprVillaCountryTree = ImportPixelSprite(TEXT("Villa_CountryTree"), TEXT("villa_country_tree.png"));
	Assets.SprVillaBush = ImportPixelSprite(TEXT("Villa_Bush"), TEXT("villa_bush.png"));
	Assets.SprVillaGrassStrip = ImportPixelSprite(TEXT("Villa_CountryGrassStrip"), TEXT("villa_country_grass_strip.png"));
	Assets.SprVillaGrassTuftTall = ImportPixelSprite(TEXT("Villa_GrassTuftTall"), TEXT("villa_grass_tuft_tall.png"));
	Assets.SprVillaGrassTuftShort = ImportPixelSprite(TEXT("Villa_GrassTuftShort"), TEXT("villa_grass_tuft_short.png"));

	Assets.SprCastleModStaircase = ImportPixelSprite(TEXT("Castle_Mod_Staircase"), TEXT("castle_mod_staircase.png"));
	Assets.SprCastleModWindow = ImportPixelSprite(TEXT("Castle_Mod_Window"), TEXT("castle_mod_window.png"));
	Assets.SprCastleModGargoyle = ImportPixelSprite(TEXT("Castle_Mod_Gargoyle"), TEXT("castle_mod_gargoyle.png"));
	Assets.SprCastleModCandles = ImportPixelSprite(TEXT("Castle_Mod_Candles"), TEXT("castle_mod_candles.png"));
	Assets.SprCastleModSkullAltar = ImportPixelSprite(TEXT("Castle_Mod_SkullAltar"), TEXT("castle_mod_skull_altar.png"));
	Assets.SprCastleModRuinWall = ImportPixelSprite(TEXT("Castle_Mod_RuinWall"), TEXT("castle_mod_ruin_wall.png"));
	Assets.SprCastleModTorchSconce = ImportPixelSprite(TEXT("Castle_Mod_TorchSconce"), TEXT("castle_mod_torch_sconce.png"));
	Assets.SprCastleModJailBars = ImportPixelSprite(TEXT("Castle_Mod_JailBars"), TEXT("castle_mod_jail_bars.png"));
	Assets.SprCastleModStoneArch = ImportPixelSprite(TEXT("Castle_Mod_StoneArch"), TEXT("castle_mod_stone_arch.png"));

	Assets.SprCastlePropDungeonDoor = ImportPixelSprite(TEXT("Castle_Prop_DungeonDoor"), TEXT("castle_prop_dungeon_door.png"));
	Assets.SprCastlePropSlitWindow = ImportPixelSprite(TEXT("Castle_Prop_SlitWindow"), TEXT("castle_prop_slit_window.png"));
	Assets.SprCastlePropCryptArch = ImportPixelSprite(TEXT("Castle_Prop_CryptArch"), TEXT("castle_prop_crypt_arch.png"));
	Assets.SprCastlePropMossColumn = ImportPixelSprite(TEXT("Castle_Prop_MossColumn"), TEXT("castle_prop_moss_column.png"));
	Assets.SprCastlePropWoodBridge = ImportPixelSprite(TEXT("Castle_Prop_WoodBridge"), TEXT("castle_prop_wood_bridge.png"));
	Assets.SprCastlePropGothicPillar = ImportPixelSprite(TEXT("Castle_Prop_GothicPillar"), TEXT("castle_prop_gothic_pillar.png"));

	// 2. Import seamless tiled pixel-art floor & wall textures and build zero-stretch world-aligned materials
	UTexture2D* TexVillaGrass = ImportPixelTexture(TEXT("T_Tile_VillaGrass"), TEXT("tile_villa_grass_top.png"), true, true);
	UTexture2D* TexVillaDirt = ImportPixelTexture(TEXT("T_Tile_VillaDirt"), TEXT("tile_villa_dirt_body.png"), true, true);
	UTexture2D* TexVillaPlat = ImportPixelTexture(TEXT("T_Tile_VillaPlat"), TEXT("tile_villa_plat_brick.png"), true, true);
	UTexture2D* TexCastleStoneBricks = ImportPixelTexture(TEXT("T_Tile_CastleStoneBricks"), TEXT("tile_castle_stone_bricks.png"), true, true);
	UTexture2D* TexCastleFlagstone = ImportPixelTexture(TEXT("T_Tile_CastleFlagstone"), TEXT("tile_castle_flagstone.png"), true, true);

	Assets.MatVillaGrassCap = CreateWorldPixelFloorMaterial(TEXT("M_Pixel_VillaGrassCap"), TexVillaGrass, TexVillaGrass, 72.0f,
		FLinearColor(1.06f, 1.12f, 1.00f, 1.0f), FLinearColor(0.76f, 0.90f, 0.72f, 1.0f));
	Assets.MatVillaDirt = CreateWorldPixelFloorMaterial(TEXT("M_Pixel_VillaDirt"), TexVillaDirt, TexVillaDirt, 72.0f,
		FLinearColor(0.95f, 0.90f, 0.86f, 1.0f), FLinearColor(0.88f, 0.82f, 0.78f, 1.0f));
	Assets.MatVillaPlat = CreateWorldPixelFloorMaterial(TEXT("M_Pixel_VillaPlat"), TexVillaGrass, TexVillaPlat, 64.0f,
		FLinearColor(1.04f, 1.10f, 0.98f, 1.0f), FLinearColor(0.96f, 0.90f, 0.84f, 1.0f));

	Assets.MatBurgoCobble = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ASSETS/Textures/mat_cobble.mat_cobble"));
	Assets.MatBurgoStone = CreateWorldPixelFloorMaterial(TEXT("M_Pixel_BurgoStone"), TexCastleStoneBricks, TexCastleStoneBricks, 96.0f,
		FLinearColor(0.88f, 0.96f, 1.12f, 1.0f), FLinearColor(0.78f, 0.86f, 1.02f, 1.0f));

	Assets.MatCastleFloor = CreateWorldPixelFloorMaterial(TEXT("M_Pixel_CastleFloor"), TexCastleFlagstone, TexCastleStoneBricks, 84.0f,
		FLinearColor(1.08f, 1.16f, 0.96f, 1.0f), FLinearColor(1.42f, 1.54f, 1.38f, 1.0f));
	Assets.MatCastleStone = CreateWorldPixelFloorMaterial(TEXT("M_Pixel_CastleStone"), TexCastleStoneBricks, TexCastleStoneBricks, 92.0f,
		FLinearColor(1.42f, 1.54f, 1.38f, 1.0f), FLinearColor(1.48f, 1.60f, 1.44f, 1.0f));
	Assets.MatCastleGoldPlat = CreateWorldPixelFloorMaterial(TEXT("M_Pixel_CastleGoldPlat"), TexCastleFlagstone, TexCastleStoneBricks, 80.0f,
		FLinearColor(1.16f, 1.22f, 1.02f, 1.0f), FLinearColor(1.45f, 1.55f, 1.38f, 1.0f));
	// Exact linear-space match to #112228 dark gothic slate wall (NEVER neon cyan!)
	Assets.MatCastleAbyssBack = CreateSolidUnlitMaterial(TEXT("M_Castle_AbyssBack"), FLinearColor(0.004f, 0.010f, 0.013f, 1.0f));

	// 3. Import Parallax Background Layers & Create World-Position Aspect-Locked Materials
	// Menu (Mountain Dusk)
	UTexture2D* TexMenuSky = ImportPixelTexture(TEXT("T_BG_Menu_Sky"), TEXT("menu_bg_sky.png"), true, false);
	UTexture2D* TexMenuFarClouds = ImportPixelTexture(TEXT("T_BG_Menu_FarClouds"), TEXT("menu_bg_far_clouds.png"), true, false);
	UTexture2D* TexMenuFarMtns = ImportPixelTexture(TEXT("T_BG_Menu_FarMtns"), TEXT("menu_bg_far_mountains.png"), true, false);
	UTexture2D* TexMenuMtns = ImportPixelTexture(TEXT("T_BG_Menu_Mtns"), TEXT("menu_bg_mountains.png"), true, false);
	UTexture2D* TexMenuTrees = ImportPixelTexture(TEXT("T_BG_Menu_Trees"), TEXT("menu_bg_trees.png"), true, false);

	Assets.MatMenuSky = CreateWorldParallaxMaterial(TEXT("M_BG_Menu_Sky"), TexMenuSky, -320.0f, 1950.0f, false);
	Assets.MatMenuFarClouds = CreateWorldParallaxMaterial(TEXT("M_BG_Menu_FarClouds"), TexMenuFarClouds, -280.0f, 1750.0f, true);
	Assets.MatMenuFarMtns = CreateWorldParallaxMaterial(TEXT("M_BG_Menu_FarMtns"), TexMenuFarMtns, -260.0f, 1480.0f, true);
	Assets.MatMenuMtns = CreateWorldParallaxMaterial(TEXT("M_BG_Menu_Mtns"), TexMenuMtns, -240.0f, 1260.0f, true);
	Assets.MatMenuTrees = CreateWorldParallaxMaterial(TEXT("M_BG_Menu_Trees"), TexMenuTrees, -220.0f, 960.0f, true);

	// Villa (Country Platform Sky/Mountains + Forest)
	UTexture2D* TexVillaSky = ImportPixelTexture(TEXT("T_BG_Villa_SkyMtns"), TEXT("villa_bg_sky_mountains.png"), true, false);
	UTexture2D* TexVillaForest = ImportPixelTexture(TEXT("T_BG_Villa_Forest"), TEXT("villa_bg_forest.png"), true, false);

	Assets.MatVillaSkyMtns = CreateWorldParallaxMaterial(TEXT("M_BG_Villa_SkyMtns"), TexVillaSky, -280.0f, 1880.0f, false);
	Assets.MatVillaForest = CreateWorldParallaxMaterial(TEXT("M_BG_Villa_Forest"), TexVillaForest, -260.0f, 1280.0f, true);

	// Burgo (Night Town 6-Layer Parallax)
	UTexture2D* TexBurgoSky = ImportPixelTexture(TEXT("T_BG_Burgo_Sky"), TEXT("burgo_bg_sky.png"), true, false);
	UTexture2D* TexBurgoClouds = ImportPixelTexture(TEXT("T_BG_Burgo_Clouds"), TEXT("burgo_bg_clouds.png"), true, false);
	UTexture2D* TexBurgoMtns = ImportPixelTexture(TEXT("T_BG_Burgo_Mtns"), TEXT("burgo_bg_mountains.png"), true, false);
	UTexture2D* TexBurgoForest = ImportPixelTexture(TEXT("T_BG_Burgo_Forest"), TEXT("burgo_bg_forest.png"), true, false);
	UTexture2D* TexBurgoFarBldgs = ImportPixelTexture(TEXT("T_BG_Burgo_FarBldgs"), TEXT("burgo_bg_far_buildings.png"), true, false);
	UTexture2D* TexBurgoTown = ImportPixelTexture(TEXT("T_BG_Burgo_Town"), TEXT("burgo_bg_town.png"), true, false);

	Assets.MatBurgoSky = CreateWorldParallaxMaterial(TEXT("M_BG_Burgo_Sky"), TexBurgoSky, -320.0f, 2000.0f, false);
	Assets.MatBurgoClouds = CreateWorldParallaxMaterial(TEXT("M_BG_Burgo_Clouds"), TexBurgoClouds, -240.0f, 1860.0f, true);
	Assets.MatBurgoMtns = CreateWorldParallaxMaterial(TEXT("M_BG_Burgo_Mtns"), TexBurgoMtns, -260.0f, 1460.0f, true);
	Assets.MatBurgoForest = CreateWorldParallaxMaterial(TEXT("M_BG_Burgo_Forest"), TexBurgoForest, -140.0f, 760.0f, true);
	Assets.MatBurgoFarBldgs = CreateWorldParallaxMaterial(TEXT("M_BG_Burgo_FarBldgs"), TexBurgoFarBldgs, -120.0f, 640.0f, true);
	Assets.MatBurgoTown = CreateWorldParallaxMaterial(TEXT("M_BG_Burgo_Town"), TexBurgoTown, -80.0f, 560.0f, true);

	// Castelo (Old Dark Castle Interior Wall — aligned to hero corridor Z=-40..860, TA_Clamp seamlessly fills dark stone up/down!)
	UTexture2D* TexCastleInterior = ImportPixelTexture(TEXT("T_BG_Castle_Interior"), TEXT("castle_bg_interior.png"), true, false);
	Assets.MatCastleInterior = CreateWorldParallaxMaterial(TEXT("M_BG_Castle_Interior"), TexCastleInterior, -40.0f, 860.0f, false,
		FLinearColor(1.06f, 1.10f, 1.12f, 1.0f));

	// 4. Sync & Recompile all Blueprints (now that S_TransitionDoor_* exists for gate_bp and ASpriteDepthActor is updated!)
	const TCHAR* BPsToSync[] = {
		TEXT("/Game/blueprints/projetil_bp.projetil_bp"),
		TEXT("/Game/blueprints/efeito_morte_bp.efeito_morte_bp"),
		TEXT("/Game/blueprints/coin_bp.coin_bp"),
		TEXT("/Game/blueprints/musica_fase_bp.musica_fase_bp"),
		TEXT("/Game/blueprints/sprite_depth_bp.sprite_depth_bp"),
		TEXT("/Game/blueprints/sprite_rotation_bp.sprite_rotation_bp"),
		TEXT("/Game/blueprints/ratinho_bp.ratinho_bp"),
		TEXT("/Game/blueprints/inimigo_bp.inimigo_bp"),
		TEXT("/Game/blueprints/gate_bp.gate_bp"),
		TEXT("/Game/blueprints/GM_MainMenu.GM_MainMenu"),
		TEXT("/Game/blueprints/GM_Gameplay.GM_Gameplay"),
	};
	for (const TCHAR* BPPath : BPsToSync)
	{
		if (!FixupAndSaveBP(BPPath))
		{
			return 1;
		}
	}

	// Ensure gate_bp CDO uses the new door.png / door-opened.png sprites directly
	if (UBlueprint* GateBPAsset = LoadObject<UBlueprint>(nullptr, TEXT("/Game/blueprints/gate_bp.gate_bp")))
	{
		if (AGateActor* GateCDO = Cast<AGateActor>(GateBPAsset->GeneratedClass ? GateBPAsset->GeneratedClass->GetDefaultObject(false) : nullptr))
		{
			if (IsValid(GateCDO->GateArchSprite) && IsValid(Assets.SprDoorOpened))
			{
				GateCDO->GateArchSprite->SetSprite(Assets.SprDoorOpened);
				GateCDO->GateArchSprite->SetRelativeLocation(FVector(4.0f, 0.0f, 92.4f));
				GateCDO->GateArchSprite->SetRelativeScale3D(FVector(5.6f, 5.6f, 5.6f));
			}
			if (IsValid(GateCDO->GatePortcullisSprite) && IsValid(Assets.SprDoorClosed))
			{
				GateCDO->GatePortcullisSprite->SetSprite(Assets.SprDoorClosed);
				GateCDO->GatePortcullisSprite->SetRelativeLocation(FVector(-4.0f, 0.0f, 92.4f));
				GateCDO->GatePortcullisSprite->SetRelativeScale3D(FVector(5.6f, 5.6f, 5.6f));
			}
			GateCDO->MarkPackageDirty();
			SaveAssetPkg(GateBPAsset);
		}
	}

	Assets.CoinBP = LoadClass<AActor>(nullptr, TEXT("/Game/blueprints/coin_bp.coin_bp_C"));
	Assets.EnemyBP = LoadClass<AActor>(nullptr, TEXT("/Game/blueprints/inimigo_bp.inimigo_bp_C"));
	Assets.GateBP = LoadClass<AActor>(nullptr, TEXT("/Game/blueprints/gate_bp.gate_bp_C"));
	Assets.PlayerBP = LoadClass<AActor>(nullptr, TEXT("/Game/blueprints/ratinho_bp.ratinho_bp_C"));
	Assets.SpriteDepthBP = LoadClass<AActor>(nullptr, TEXT("/Game/blueprints/sprite_depth_bp.sprite_depth_bp_C"));

	Assets.FB_Skeleton = LoadObject<UPaperFlipbook>(nullptr, TEXT("/Game/sprites/esqueleto/esqueleto_walk_fb.esqueleto_walk_fb"));
	Assets.FB_Bat = LoadObject<UPaperFlipbook>(nullptr, TEXT("/Game/sprites/morcego/morcego_fb.morcego_fb"));
	Assets.FB_Hellhound = LoadObject<UPaperFlipbook>(nullptr, TEXT("/Game/sprites/hell_hound/hell_hound_fb.hell_hound_fb"));
	Assets.FB_Ogre = LoadObject<UPaperFlipbook>(nullptr, TEXT("/Game/sprites/ogre/ogre_fb.ogre_fb"));

	if (!Assets.CubeMesh || !Assets.PlaneMesh || !Assets.CoinBP || !Assets.EnemyBP || !Assets.GateBP || !Assets.PlayerBP || !Assets.SpriteDepthBP ||
		!Assets.MatMenuSky || !Assets.MatVillaSkyMtns || !Assets.MatBurgoSky || !Assets.MatCastleInterior || !Assets.SprDoorClosed)
	{
		UE_LOG(LogTemp, Error, TEXT("ProjetoBuildLevels: Missing required core assets/BPs/overhaul materials"));
		return 1;
	}

	if (!BuildMenuMap(Assets)) return 1;
	if (!BuildVillaMap(Assets)) return 1;
	if (!BuildBurgoMap(Assets)) return 1;
	if (!BuildCasteloMap(Assets)) return 1;

	UE_LOG(LogTemp, Display, TEXT("ProjetoBuildLevels: COMPLETE (pixel-art parallax backgrounds, 2.5D SpriteDepthActor props, pixel grass/stone floors, door.png transition gates)"));
	return 0;
}
