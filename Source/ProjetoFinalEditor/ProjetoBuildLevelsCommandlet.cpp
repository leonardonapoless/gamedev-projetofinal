#include "ProjetoBuildLevelsCommandlet.h"

#include "Actors/BouncePadActor.h"
#include "Actors/CheckpointActor.h"
#include "Actors/CoinActor.h"
#include "Actors/DestructibleCrateActor.h"
#include "Actors/EfeitoMorteActor.h"
#include "Actors/FloatingDreamPropActor.h"
#include "Actors/GateActor.h"
#include "Actors/HazardActor.h"
#include "Actors/InimigoActor.h"
#include "Actors/MenuMusicPlayerActor.h"
#include "Actors/MovingPlatformActor.h"
#include "Actors/MusicaFaseActor.h"
#include "Actors/ProjetilActor.h"
#include "Actors/SpriteDepthActor.h"
#include "Actors/SpriteRotationActor.h"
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
#include "Materials/MaterialExpressionTextureSample.h"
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
#include "UObject/Package.h"
#include "UObject/UnrealType.h"

namespace
{
	const FString SkyPngDir = TEXT("/Users/leonardonapoles/.gemini/antigravity/brain/9d47c8e3-e744-4768-b930-131d878d4057/scratch/dreamcore_pngs");

	struct FLevelAssets
	{
		UStaticMesh* CubeMesh = nullptr;
		UStaticMesh* PlaneMesh = nullptr;
		UMaterialInterface* MatGrass = nullptr;
		UMaterialInterface* MatBricks = nullptr;
		UMaterialInterface* MatCobble = nullptr;
		UMaterialInterface* MatCastleFloor = nullptr;
		UMaterialInterface* MatCastleStone = nullptr;

		UMaterialInterface* MatSkyMenu = nullptr;
		UMaterialInterface* MatSkyVilla = nullptr;
		UMaterialInterface* MatSkyBurgo = nullptr;
		UMaterialInterface* MatSkyCastelo = nullptr;
		UMaterialInterface* MatParallaxTown = nullptr;
		UMaterialInterface* MatParallaxCastle = nullptr;

		UClass* CoinBP = nullptr;
		UClass* EnemyBP = nullptr;
		UClass* GateBP = nullptr;
		UClass* PlayerBP = nullptr;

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
		return UPackage::SavePackage(Pkg, Asset, RF_Public | RF_Standalone, *Filename, GError, nullptr, false, true, SAVE_NoError);
	}

	UTexture2D* ImportWorldTexture(const FString& AssetName, const FString& PngPath)
	{
		TArray<uint8> Bytes;
		if (!FFileHelper::LoadFileToArray(Bytes, *PngPath) || Bytes.Num() == 0)
		{
			UE_LOG(LogTemp, Error, TEXT("ProjetoBuildLevels: Missing sky PNG %s"), *PngPath);
			return nullptr;
		}
		const FString PkgPath = FString::Printf(TEXT("/Game/ASSETS/Dreamcore/%s"), *AssetName);
		UPackage* Pkg = CreatePackage(*PkgPath);
		Pkg->FullyLoad();

		UTextureFactory* Factory = NewObject<UTextureFactory>();
		Factory->AddToRoot();
		Factory->SuppressImportOverwriteDialog();
		Factory->LODGroup = TEXTUREGROUP_World;
		Factory->CompressionSettings = TC_Default;

		const uint8* Ptr = Bytes.GetData();
		UObject* Imported = Factory->FactoryCreateBinary(UTexture2D::StaticClass(), Pkg, *AssetName, RF_Public | RF_Standalone, nullptr, TEXT("png"), Ptr, Ptr + Bytes.Num(), GWarn);
		Factory->RemoveFromRoot();

		UTexture2D* Tex = Cast<UTexture2D>(Imported);
		if (!Tex) return nullptr;
		Tex->SRGB = true;
		Tex->Filter = TF_Bilinear;
		Tex->AddressX = TA_Clamp;
		Tex->AddressY = TA_Clamp;
		Tex->UpdateResource();
		SaveAssetPkg(Tex);
		return Tex;
	}

	UMaterial* CreateUnlitTextureMaterial(const FString& AssetName, UTexture2D* Tex, bool bMasked = false)
	{
		if (!Tex) return nullptr;
		const FString PkgPath = FString::Printf(TEXT("/Game/ASSETS/Dreamcore/%s"), *AssetName);
		UPackage* Pkg = CreatePackage(*PkgPath);
		Pkg->FullyLoad();

		UMaterial* Mat = NewObject<UMaterial>(Pkg, *AssetName, RF_Public | RF_Standalone);
		Mat->SetShadingModel(MSM_Unlit);
		Mat->TwoSided = true;
		Mat->BlendMode = bMasked ? BLEND_Masked : BLEND_Opaque;

		UMaterialExpressionTextureSample* Sample = NewObject<UMaterialExpressionTextureSample>(Mat);
		Sample->Texture = Tex;
		Sample->SamplerType = SAMPLERTYPE_Color;
		Sample->MaterialExpressionEditorX = -280;
		Sample->MaterialExpressionEditorY = 0;
		Mat->Expressions.Add(Sample);

		Mat->EmissiveColor.Expression = Sample;
		Mat->EmissiveColor.Mask = 1;
		Mat->EmissiveColor.MaskR = 1;
		Mat->EmissiveColor.MaskG = 1;
		Mat->EmissiveColor.MaskB = 1;
		Mat->EmissiveColor.MaskA = 0;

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

		// Strip old baked BSP geometry completely so ghost white brick walls can NEVER appear!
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

			// Keep world settings, default brush, default physics volume, level blueprint, and stage music players
			if (A->IsA<AWorldSettings>() ||
				A == DefaultBrush ||
				A->IsA<ADefaultPhysicsVolume>() ||
				ClassPath.Contains(TEXT("musica_fase_bp")) ||
				ClassPath.Contains(TEXT("LevelScriptActor")))
			{
				continue;
			}

			// Remove all geometry, lights, fog, sky spheres, old BSP brushes, old menu music, sprites, and gameplay blueprints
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

	// Non-overlapping ground slab + top trim cap (zero Z-fighting!)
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

	// Huge unlit Dreamcore Sky plane facing -X camera
	void AddDreamcoreSkyBackdrop(ULevel* Level, const FLevelAssets& Assets, UMaterialInterface* SkyMat, float CenterY, float WidthY, float HeightZ, float CenterZ = 620.0f)
	{
		if (!Assets.PlaneMesh || !SkyMat) return;
		// Plane is in X-Y with +Z normal; Rotate (Pitch=90, Yaw=0, Roll=0) aims normal at -X, local X=World+Z, local Y=World+Y -> wait:
		// Scale X stretches along World Z (Height), Scale Y stretches along World Y (Width)!
		AStaticMeshActor* SkyPlane = SpawnRawActor<AStaticMeshActor>(Level, AStaticMeshActor::StaticClass(), TEXT("Dreamcore_SkyBackdrop"),
			FVector(5600.0f, CenterY, CenterZ), FRotator(90.0f, 0.0f, 0.0f), FVector(HeightZ / 100.0f, WidthY / 100.0f, 1.0f), TEXT("Scenery"));
		if (SkyPlane && SkyPlane->GetStaticMeshComponent())
		{
			UStaticMeshComponent* SMC = SkyPlane->GetStaticMeshComponent();
			SMC->SetStaticMesh(Assets.PlaneMesh);
			SMC->SetMaterial(0, SkyMat);
			SMC->SetCollisionProfileName(TEXT("NoCollision"));
			SMC->SetCastShadow(false);
		}
	}

	void AddParallaxLayer(ULevel* Level, const FLevelAssets& Assets, const FString& Name, UMaterialInterface* Mat,
		float YStart, float YEnd, float CenterZ, float HeightZ, float XPos)
	{
		if (!Assets.PlaneMesh || !Mat) return;
		const float WidthY = YEnd - YStart;
		const float CenterY = 0.5f * (YStart + YEnd);
		AStaticMeshActor* Panel = SpawnRawActor<AStaticMeshActor>(Level, AStaticMeshActor::StaticClass(), Name,
			FVector(XPos, CenterY, CenterZ), FRotator(90.0f, 0.0f, 0.0f), FVector(HeightZ / 100.0f, WidthY / 100.0f, 1.0f), TEXT("Scenery"));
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
		}
	}

	// Places a front-facing PaperSprite with its bottom mathematically flush on ZGround (no flying or sinking!)
	void AddGroundedSpriteProp(ULevel* Level, const FString& Name, const TCHAR* SpritePath,
		float XPos, float YPos, float ZGround, float ScaleVal, const FLinearColor& Tint = FLinearColor::White, float ExtraZOffset = 0.0f)
	{
		UPaperSprite* Spr = LoadObject<UPaperSprite>(nullptr, SpritePath);
		if (!Spr)
		{
			UE_LOG(LogTemp, Warning, TEXT("ProjetoBuildLevels: Missing sprite %s"), SpritePath);
			return;
		}

		const FBoxSphereBounds Bounds = Spr->GetRenderBounds();
		const float PivotToBottom = (Bounds.BoxExtent.Z - Bounds.Origin.Z) * ScaleVal;
		const float ZPos = ZGround + PivotToBottom + ExtraZOffset;

		if (APaperSpriteActor* Actor = SpawnRawActor<APaperSpriteActor>(Level, APaperSpriteActor::StaticClass(), Name,
			FVector(XPos, YPos, ZPos), FRotator(0.0f, 90.0f, 0.0f), FVector(ScaleVal), TEXT("Scenery")))
		{
			if (UPaperSpriteComponent* Comp = Actor->GetRenderComponent())
			{
				Comp->SetSprite(Spr);
				Comp->SetSpriteColor(Tint);
				Comp->SetCollisionProfileName(TEXT("NoCollision"));
			}
		}
	}

	void AddFloatingDreamProp(ULevel* Level, const FString& Name, const TCHAR* SpritePath,
		const FVector& Loc, float ScaleVal, float HoverAmp, float HoverSpeed, float Phase, const FLinearColor& Tint)
	{
		UPaperSprite* Spr = LoadObject<UPaperSprite>(nullptr, SpritePath);
		if (!Spr) return;
		if (AFloatingDreamPropActor* Prop = SpawnRawActor<AFloatingDreamPropActor>(Level, AFloatingDreamPropActor::StaticClass(), Name,
			Loc, FRotator::ZeroRotator, FVector(ScaleVal), TEXT("Scenery")))
		{
			Prop->Sprite = Spr;
			Prop->SpriteTint = Tint;
			Prop->HoverAmplitude = HoverAmp;
			Prop->HoverSpeed = HoverSpeed;
			Prop->PhaseOffset = Phase;
			if (IsValid(Prop->SpriteComp))
			{
				Prop->SpriteComp->SetSprite(Spr);
				Prop->SpriteComp->SetSpriteColor(Tint);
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

	void AddCheckpoint(ULevel* Level, const FString& Name, float Y, float ZTop)
	{
		SpawnRawActor<ACheckpointActor>(Level, ACheckpointActor::StaticClass(), Name, FVector(1740.0f, Y, ZTop + 36.0f), FRotator::ZeroRotator, FVector::OneVector, TEXT("Gameplay"));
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

		// Dreamcore Twilight Atmosphere (soft violet-amber dream haze, zero harsh blowout)
		AddAtmosphere(Level, FRotator(-24.0f, -38.0f, 0.0f), FLinearColor(1.0f, 0.80f, 0.62f), 2.1f,
			FLinearColor(0.46f, 0.48f, 0.84f), 1.25f, FLinearColor(0.24f, 0.20f, 0.42f), 0.0022f, 0.72f, 0.36f);

		AddDreamcoreSkyBackdrop(Level, Assets, Assets.MatSkyMenu, 180.0f, 9000.0f, 4500.0f, 520.0f);
		if (Assets.MatParallaxTown)
		{
			AddParallaxLayer(Level, Assets, TEXT("Menu_ParallaxTown1"), Assets.MatParallaxTown, -1800.0f, 600.0f, 220.0f, 920.0f, 3900.0f);
			AddParallaxLayer(Level, Assets, TEXT("Menu_ParallaxTown2"), Assets.MatParallaxTown, 600.0f, 3000.0f, 220.0f, 920.0f, 3900.0f);
		}

		// Grounded wide terrace spanning far beyond camera edges
		AddGroundSlab(Level, Assets, TEXT("Menu_Terrace"), -2600.0f, 2800.0f, 0.0f, Assets.MatCobble, Assets.MatGrass);

		// Grounded pixel-art village + distant castle diorama on right half (cleanly framed opposite the left grimoire menu)
		AddGroundedSpriteProp(Level, TEXT("Menu_WoodenHouse"), TEXT("/Game/ASSETS/Textures/wooden-house_Sprite.wooden-house_Sprite"), 2160.0f, 280.0f, 0.0f, 3.8f);
		AddGroundedSpriteProp(Level, TEXT("Menu_PlantHouse"), TEXT("/Game/ASSETS/Textures/plant-house_Sprite.plant-house_Sprite"), 2300.0f, 760.0f, 0.0f, 3.6f);
		AddGroundedSpriteProp(Level, TEXT("Menu_CastleKeep"), TEXT("/Game/ASSETS/Textures/castle-keep_Sprite.castle-keep_Sprite"), 2950.0f, 540.0f, 0.0f, 5.2f, FLinearColor(0.84f, 0.80f, 0.96f, 1.0f));
		AddGroundedSpriteProp(Level, TEXT("Menu_CastleTower"), TEXT("/Game/ASSETS/Textures/castle-tower_Sprite.castle-tower_Sprite"), 2860.0f, 1020.0f, 0.0f, 4.6f, FLinearColor(0.84f, 0.80f, 0.96f, 1.0f));

		AddGroundedSpriteProp(Level, TEXT("Menu_Pine_L1"), TEXT("/Game/sprites/pine_Sprite_0.pine_Sprite_0"), 2480.0f, -380.0f, 0.0f, 4.4f, FLinearColor(0.82f, 0.86f, 0.95f, 1.0f));
		AddGroundedSpriteProp(Level, TEXT("Menu_Pine_R1"), TEXT("/Game/sprites/pine_Sprite_0.pine_Sprite_0"), 2560.0f, 1140.0f, 0.0f, 4.2f, FLinearColor(0.82f, 0.86f, 0.95f, 1.0f));
		AddGroundedSpriteProp(Level, TEXT("Menu_Tree_R1"), TEXT("/Game/sprites/tree_Sprite_0.tree_Sprite_0"), 2120.0f, 1050.0f, 0.0f, 4.0f);
		AddGroundedSpriteProp(Level, TEXT("Menu_Bush_FG1"), TEXT("/Game/ASSETS/Textures/bush_Sprite.bush_Sprite"), 1920.0f, 60.0f, 0.0f, 2.2f);
		AddGroundedSpriteProp(Level, TEXT("Menu_Bush_FG2"), TEXT("/Game/ASSETS/Textures/bush_Sprite.bush_Sprite"), 1940.0f, 520.0f, 0.0f, 2.0f);
		AddGroundedSpriteProp(Level, TEXT("Menu_Sign"), TEXT("/Game/ASSETS/Textures/sign_Sprite.sign_Sprite"), 1860.0f, -80.0f, 0.0f, 2.6f);
		AddGroundedSpriteProp(Level, TEXT("Menu_Brazier"), TEXT("/Game/ASSETS/Textures/fire-brazier_Sprite.fire-brazier_Sprite"), 1840.0f, 180.0f, 0.0f, 3.0f);

		// Floating Dreamcore Arch high in sky right
		AddFloatingDreamProp(Level, TEXT("Menu_DreamArch"), TEXT("/Game/ASSETS/Textures/castle-arch_Sprite.castle-arch_Sprite"),
			FVector(3250.0f, 160.0f, 540.0f), 4.0f, 20.0f, 0.7f, 0.5f, FLinearColor(0.84f, 0.78f, 0.98f, 0.92f));

		AddPointLight(Level, TEXT("Menu_BrazierLight"), FVector(1740.0f, 180.0f, 110.0f), FLinearColor(1.0f, 0.64f, 0.24f), 9500.0f, 680.0f);
		AddPointLight(Level, TEXT("Menu_WindowGlow"), FVector(2020.0f, 360.0f, 160.0f), FLinearColor(1.0f, 0.76f, 0.42f), 7800.0f, 560.0f);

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

		// Weirdcore Daylight Atmosphere (rich blue sky + pastel lavender depth tint, NEVER blinding white!)
		AddAtmosphere(Level, FRotator(-34.0f, -25.0f, 0.0f), FLinearColor(1.0f, 0.90f, 0.72f), 2.8f,
			FLinearColor(0.56f, 0.74f, 0.98f), 1.35f, FLinearColor(0.62f, 0.72f, 0.96f), 0.0018f, 0.45f, 0.22f);

		AddDreamcoreSkyBackdrop(Level, Assets, Assets.MatSkyVilla, 550.0f, 14000.0f, 7000.0f, 820.0f);

		// Playable Ground Slabs extended well past camera edges (-3800..-2350 & 3450..4900 decorative outer shelves)
		AddGroundSlab(Level, Assets, TEXT("Villa_Slab1"), -3850.0f, -1050.0f, 0.0f, Assets.MatBricks, Assets.MatGrass);
		AddGroundSlab(Level, Assets, TEXT("Villa_Slab2"), -830.0f, 420.0f, 40.0f, Assets.MatBricks, Assets.MatGrass);
		AddGroundSlab(Level, Assets, TEXT("Villa_Slab3"), 880.0f, 1950.0f, 20.0f, Assets.MatBricks, Assets.MatGrass);
		AddGroundSlab(Level, Assets, TEXT("Villa_Slab4"), 2190.0f, 4950.0f, 60.0f, Assets.MatBricks, Assets.MatGrass);

		AddInvisibleBounds(Level, Assets, PlayMinY, PlayMaxY);

		// Elevated Platforms & Dreamcore Canopy
		AddFloatingPlatform(Level, Assets, TEXT("Villa_Plat1"), -1750.0f, -1420.0f, 145.0f, Assets.MatCobble);
		AddFloatingPlatform(Level, Assets, TEXT("Villa_Plat2"), -520.0f, -160.0f, 190.0f, Assets.MatCobble);
		AddFloatingPlatform(Level, Assets, TEXT("Villa_SecretTreetop"), -320.0f, 60.0f, 410.0f, Assets.MatGrass);
		AddFloatingPlatform(Level, Assets, TEXT("Villa_Plat3"), 1220.0f, 1620.0f, 180.0f, Assets.MatCobble);
		AddFloatingPlatform(Level, Assets, TEXT("Villa_Plat4"), 2460.0f, 2820.0f, 210.0f, Assets.MatCobble);

		AddPlayerWithBounds(Level, Assets, -2120.0f, 88.0f, PlayMinY, PlayMaxY);

		// Treasure Chests, Bounce Pads, Hazards, Moving Boat & Checkpoint
		AddChest(Level, TEXT("Villa_Chest1"), -1850.0f, 0.0f, 3, false);
		AddChest(Level, TEXT("Villa_SecretChest"), -130.0f, 410.0f, 4, true);
		AddBouncePad(Level, TEXT("Villa_Bounce1"), -190.0f, 190.0f, 1280.0f);
		AddHazard(Level, TEXT("Villa_Spike1"), 150.0f, 40.0f);
		AddMovingPlatform(Level, Assets, TEXT("Villa_BoatPlatform"), 470.0f, 45.0f, FVector(0.0f, 350.0f, 0.0f), 1.15f, 0.0f, Assets.MatCobble, 2.4f);
		AddCheckpoint(Level, TEXT("Villa_Checkpoint"), 980.0f, 20.0f);
		AddHazard(Level, TEXT("Villa_Spike2"), 1420.0f, 20.0f);
		AddChest(Level, TEXT("Villa_Chest2"), 1780.0f, 20.0f, 3, true);
		AddGate(Level, Assets, TEXT("portao_para_burgo"), 3200.0f, 60.0f, FName(TEXT("2-burgo")), false);

		// Reachable Coins & Parabolic Arcs (Total = 3*4 + 4 + chest(3+4+3) = 26 exact coins!)
		AddCoinArc(Level, Assets, TEXT("Villa_Chasm1Coin"), -1060.0f, -820.0f, 80.0f, 195.0f, 3);
		AddCoinArc(Level, Assets, TEXT("Villa_Plat1Coins"), -1690.0f, -1480.0f, 195.0f, 225.0f, 3);
		AddCoinArc(Level, Assets, TEXT("Villa_StreamCoins"), 480.0f, 820.0f, 125.0f, 240.0f, 3);
		AddCoinArc(Level, Assets, TEXT("Villa_Chasm3Coins"), 1950.0f, 2190.0f, 100.0f, 215.0f, 3);
		AddCoin(Level, Assets, TEXT("Villa_Plat3Coin1"), 1350.0f, 235.0f);
		AddCoin(Level, Assets, TEXT("Villa_Plat3Coin2"), 1490.0f, 235.0f);
		AddCoin(Level, Assets, TEXT("Villa_Plat4Coin1"), 2580.0f, 265.0f);
		AddCoin(Level, Assets, TEXT("Villa_Plat4Coin2"), 2700.0f, 265.0f);

		// Curated Enemy Encounters (6 varied enemies)
		AddEnemy(Level, Assets, TEXT("esqueleto_villa_1"), -1380.0f, 52.0f, Assets.FB_Skeleton, EEnemyArchetype::Skeleton, false, 165.0f, 220.0f, 1);
		AddEnemy(Level, Assets, TEXT("morcego_villa_1"), -620.0f, 250.0f, Assets.FB_Bat, EEnemyArchetype::Bat, true, 195.0f, 250.0f, 1);
		AddEnemy(Level, Assets, TEXT("esqueleto_villa_2"), -260.0f, 92.0f, Assets.FB_Skeleton, EEnemyArchetype::Skeleton, false, 175.0f, 240.0f, 1);
		AddEnemy(Level, Assets, TEXT("hellhound_villa_1"), 1480.0f, 72.0f, Assets.FB_Hellhound, EEnemyArchetype::Hellhound, false, 235.0f, 260.0f, 2);
		AddEnemy(Level, Assets, TEXT("morcego_villa_2"), 1720.0f, 260.0f, Assets.FB_Bat, EEnemyArchetype::Bat, true, 210.0f, 260.0f, 1);
		AddEnemy(Level, Assets, TEXT("esqueleto_villa_3"), 2640.0f, 112.0f, Assets.FB_Skeleton, EEnemyArchetype::Skeleton, false, 190.0f, 250.0f, 2);

		// Grounded Pixel-Art Village Scenery + Edge Landmarks + Surreal Dreamcore Floating Props
		AddGroundedSpriteProp(Level, TEXT("Villa_LeftArch"), TEXT("/Game/ASSETS/Textures/castle-arch_Sprite.castle-arch_Sprite"), 1860.0f, -2420.0f, 0.0f, 3.8f, FLinearColor(0.84f, 0.88f, 0.98f, 1.0f));
		AddGroundedSpriteProp(Level, TEXT("Villa_LeftTree"), TEXT("/Game/sprites/pine_Sprite_0.pine_Sprite_0"), 2200.0f, -2680.0f, 0.0f, 4.4f);
		AddGroundedSpriteProp(Level, TEXT("Villa_Sign"), TEXT("/Game/ASSETS/Textures/sign_Sprite.sign_Sprite"), 1860.0f, -1960.0f, 0.0f, 2.5f);
		AddGroundedSpriteProp(Level, TEXT("Villa_StrawHouse"), TEXT("/Game/ASSETS/Textures/straw-house_Sprite.straw-house_Sprite"), 2140.0f, -1620.0f, 0.0f, 3.6f);
		AddGroundedSpriteProp(Level, TEXT("Villa_WoodenHouse"), TEXT("/Game/ASSETS/Textures/wooden-house_Sprite.wooden-house_Sprite"), 2160.0f, -450.0f, 40.0f, 3.8f);
		AddGroundedSpriteProp(Level, TEXT("Villa_TreeHouse"), TEXT("/Game/ASSETS/Textures/tree-house_Sprite.tree-house_Sprite"), 2180.0f, 1180.0f, 20.0f, 3.8f);
		AddGroundedSpriteProp(Level, TEXT("Villa_PlantHouse"), TEXT("/Game/ASSETS/Textures/plant-house_Sprite.plant-house_Sprite"), 2140.0f, 2480.0f, 60.0f, 3.6f);
		AddGroundedSpriteProp(Level, TEXT("Villa_RightArch"), TEXT("/Game/ASSETS/Textures/castle-arch_Sprite.castle-arch_Sprite"), 1900.0f, 3550.0f, 60.0f, 3.8f, FLinearColor(0.86f, 0.86f, 0.96f, 1.0f));
		AddGroundedSpriteProp(Level, TEXT("Villa_DistantKeep"), TEXT("/Game/ASSETS/Textures/castle-keep_Sprite.castle-keep_Sprite"), 2850.0f, 3900.0f, 60.0f, 5.2f, FLinearColor(0.84f, 0.82f, 0.98f, 1.0f));

		AddPointLight(Level, TEXT("Villa_Lamp1"), FVector(1940.0f, -1580.0f, 130.0f), FLinearColor(1.0f, 0.78f, 0.42f), 6500.0f, 520.0f);
		AddPointLight(Level, TEXT("Villa_Lamp2"), FVector(1940.0f, -420.0f, 170.0f), FLinearColor(1.0f, 0.78f, 0.42f), 6500.0f, 520.0f);

		const float TreeYs[] = { -2220.0f, -1250.0f, -720.0f, 120.0f, 980.0f, 1780.0f, 2260.0f, 2960.0f };
		const float TreeZ[] = { 0.0f, 0.0f, 40.0f, 40.0f, 20.0f, 20.0f, 60.0f, 60.0f };
		for (int32 i = 0; i < UE_ARRAY_COUNT(TreeYs); ++i)
		{
			const TCHAR* Spr = (i % 2 == 0) ? TEXT("/Game/sprites/tree_Sprite_0.tree_Sprite_0") : TEXT("/Game/sprites/pine_Sprite_0.pine_Sprite_0");
			AddGroundedSpriteProp(Level, FString::Printf(TEXT("Villa_Tree_%d"), i + 1), Spr, 2460.0f + (i % 3) * 140.0f, TreeYs[i], TreeZ[i], 4.2f);
		}

		// Surreal Dreamcore Floating Sky Monuments (columns, palms, arches drifting silently in sky)
		AddFloatingDreamProp(Level, TEXT("Villa_DreamPillar1"), TEXT("/Game/ASSETS/Textures/stone-pillar_Sprite.stone-pillar_Sprite"),
			FVector(3100.0f, -1450.0f, 470.0f), 3.6f, 22.0f, 0.75f, 0.0f, FLinearColor(0.90f, 0.88f, 1.0f, 0.90f));
		AddFloatingDreamProp(Level, TEXT("Villa_DreamArch1"), TEXT("/Game/ASSETS/Textures/castle-arch_Sprite.castle-arch_Sprite"),
			FVector(3250.0f, 380.0f, 540.0f), 4.0f, 26.0f, 0.65f, 1.8f, FLinearColor(0.88f, 0.86f, 1.0f, 0.88f));
		AddFloatingDreamProp(Level, TEXT("Villa_DreamPalm"), TEXT("/Game/ASSETS/Textures/palm_Sprite.palm_Sprite"),
			FVector(3050.0f, 1850.0f, 510.0f), 3.4f, 18.0f, 0.90f, 3.1f, FLinearColor(0.92f, 0.84f, 1.0f, 0.90f));
		AddFloatingDreamProp(Level, TEXT("Villa_DreamTower"), TEXT("/Game/ASSETS/Textures/castle-tower_Sprite.castle-tower_Sprite"),
			FVector(3320.0f, 2800.0f, 560.0f), 3.8f, 20.0f, 0.60f, 4.4f, FLinearColor(0.84f, 0.80f, 0.98f, 0.86f));

		AddGroundedSpriteProp(Level, TEXT("Villa_FG_Bush1"), TEXT("/Game/ASSETS/Textures/bush_Sprite.bush_Sprite"), 1580.0f, -1200.0f, 0.0f, 1.8f, FLinearColor(0.42f, 0.48f, 0.42f, 1.0f), -12.0f);
		AddGroundedSpriteProp(Level, TEXT("Villa_FG_Bush2"), TEXT("/Game/ASSETS/Textures/bush_Sprite.bush_Sprite"), 1580.0f, 1850.0f, 20.0f, 1.8f, FLinearColor(0.42f, 0.48f, 0.42f, 1.0f), -12.0f);

		return SaveLevelMap(Pkg, World, MapPath);
	}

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

		// Surreal Twilight Dreamcore Dusk
		AddAtmosphere(Level, FRotator(-28.0f, -40.0f, 0.0f), FLinearColor(0.68f, 0.70f, 1.0f), 1.75f,
			FLinearColor(0.38f, 0.42f, 0.72f), 1.15f, FLinearColor(0.32f, 0.24f, 0.48f), 0.0024f, 0.78f, 0.34f);

		AddDreamcoreSkyBackdrop(Level, Assets, Assets.MatSkyBurgo, 800.0f, 15000.0f, 7500.0f, 820.0f);
		if (Assets.MatParallaxTown)
		{
			AddParallaxLayer(Level, Assets, TEXT("Burgo_ParallaxTown1"), Assets.MatParallaxTown, -3400.0f, -200.0f, 280.0f, 1100.0f, 3950.0f);
			AddParallaxLayer(Level, Assets, TEXT("Burgo_ParallaxTown2"), Assets.MatParallaxTown, -200.0f, 3000.0f, 280.0f, 1100.0f, 3950.0f);
			AddParallaxLayer(Level, Assets, TEXT("Burgo_ParallaxTown3"), Assets.MatParallaxTown, 3000.0f, 5800.0f, 280.0f, 1100.0f, 3950.0f);
		}

		// Multi-tier cobbled town slabs extending past bounds
		AddGroundSlab(Level, Assets, TEXT("Burgo_Slab1"), -3850.0f, -950.0f, 0.0f, Assets.MatBricks, Assets.MatCobble);
		AddGroundSlab(Level, Assets, TEXT("Burgo_Slab2"), -710.0f, 450.0f, 60.0f, Assets.MatBricks, Assets.MatCobble);
		AddGroundSlab(Level, Assets, TEXT("Burgo_Slab3"), 950.0f, 2050.0f, 20.0f, Assets.MatBricks, Assets.MatCobble);
		AddGroundSlab(Level, Assets, TEXT("Burgo_Slab4"), 2380.0f, 5350.0f, 80.0f, Assets.MatBricks, Assets.MatCobble);

		AddInvisibleBounds(Level, Assets, PlayMinY, PlayMaxY);

		AddFloatingPlatform(Level, Assets, TEXT("Burgo_Plat1"), -1720.0f, -1350.0f, 155.0f, Assets.MatBricks);
		AddFloatingPlatform(Level, Assets, TEXT("Burgo_Plat2"), -420.0f, 60.0f, 235.0f, Assets.MatBricks);
		AddFloatingPlatform(Level, Assets, TEXT("Burgo_RoofSecret"), 100.0f, 420.0f, 430.0f, Assets.MatCobble);
		AddFloatingPlatform(Level, Assets, TEXT("Burgo_Plat3"), 1320.0f, 1740.0f, 195.0f, Assets.MatBricks);
		AddFloatingPlatform(Level, Assets, TEXT("Burgo_BridgeHigh"), 2680.0f, 3120.0f, 245.0f, Assets.MatBricks);

		AddPlayerWithBounds(Level, Assets, -2120.0f, 88.0f, PlayMinY, PlayMaxY);

		AddChest(Level, TEXT("Burgo_Chest1"), -1840.0f, 0.0f, 3, false);
		AddHazard(Level, TEXT("Burgo_Spike1"), -1280.0f, 0.0f);
		AddBouncePad(Level, TEXT("Burgo_Bounce1"), -180.0f, 235.0f, 1340.0f);
		AddChest(Level, TEXT("Burgo_SecretChest"), 260.0f, 430.0f, 4, true);
		AddHazard(Level, TEXT("Burgo_Spike2"), 120.0f, 60.0f);
		AddMovingPlatform(Level, Assets, TEXT("Burgo_Ferry1"), 520.0f, 65.0f, FVector(0.0f, 360.0f, 0.0f), 1.30f, 0.0f, Assets.MatCobble, 2.5f);
		AddCheckpoint(Level, TEXT("Burgo_Checkpoint"), 1040.0f, 20.0f);
		AddHazard(Level, TEXT("Burgo_Spike3"), 1500.0f, 20.0f);
		AddChest(Level, TEXT("Burgo_Chest2"), 1880.0f, 20.0f, 3, true);
		AddMovingPlatform(Level, Assets, TEXT("Burgo_Elevator"), 2160.0f, 50.0f, FVector(0.0f, 140.0f, 145.0f), 1.40f, 1.0f, Assets.MatBricks, 2.4f);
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

		AddGroundedSpriteProp(Level, TEXT("Burgo_LeftGate"), TEXT("/Game/ASSETS/Textures/brick-column_Sprite.brick-column_Sprite"), 1860.0f, -2420.0f, 0.0f, 3.8f);
		AddGroundedSpriteProp(Level, TEXT("Burgo_Tavern"), TEXT("/Game/ASSETS/Textures/tavern-house_Sprite.tavern-house_Sprite"), 2160.0f, -1550.0f, 0.0f, 3.8f);
		AddGroundedSpriteProp(Level, TEXT("Burgo_Brick"), TEXT("/Game/ASSETS/Textures/brick-house_Sprite.brick-house_Sprite"), 2160.0f, -200.0f, 60.0f, 3.8f);
		AddGroundedSpriteProp(Level, TEXT("Burgo_House1"), TEXT("/Game/ASSETS/Textures/burgo-house_Sprite.burgo-house_Sprite"), 2140.0f, 1450.0f, 20.0f, 3.8f);
		AddGroundedSpriteProp(Level, TEXT("Burgo_House2"), TEXT("/Game/ASSETS/Textures/brick-house_Sprite.brick-house_Sprite"), 2180.0f, 2950.0f, 80.0f, 4.0f);
		AddGroundedSpriteProp(Level, TEXT("Burgo_FarKeep"), TEXT("/Game/ASSETS/Textures/castle-keep_Sprite.castle-keep_Sprite"), 2860.0f, 4150.0f, 80.0f, 5.4f, FLinearColor(0.84f, 0.78f, 0.96f, 1.0f));

		const float LampYs[] = { -1950.0f, -1100.0f, -450.0f, 280.0f, 1180.0f, 1850.0f, 2600.0f, 3380.0f };
		for (int32 i = 0; i < UE_ARRAY_COUNT(LampYs); ++i)
		{
			const float ZGround = (LampYs[i] < -950.0f) ? 0.0f : (LampYs[i] < 450.0f) ? 60.0f : (LampYs[i] < 2050.0f) ? 20.0f : 80.0f;
			AddGroundedSpriteProp(Level, FString::Printf(TEXT("Burgo_Lamp_%d"), i + 1), TEXT("/Game/ASSETS/Textures/street-lamp_Sprite.street-lamp_Sprite"),
				1900.0f, LampYs[i], ZGround, 2.8f);
			AddPointLight(Level, FString::Printf(TEXT("Burgo_WarmLight_%d"), i + 1), FVector(1780.0f, LampYs[i], ZGround + 165.0f),
				FLinearColor(1.0f, 0.66f, 0.28f), 8500.0f, 560.0f);
		}
		AddGroundedSpriteProp(Level, TEXT("Burgo_Cypress1"), TEXT("/Game/ASSETS/Textures/burgo-cypress_Sprite.burgo-cypress_Sprite"), 2460.0f, -760.0f, 0.0f, 4.2f);
		AddGroundedSpriteProp(Level, TEXT("Burgo_Cypress2"), TEXT("/Game/ASSETS/Textures/burgo-tree_Sprite.burgo-tree_Sprite"), 2520.0f, 820.0f, 20.0f, 4.2f);
		AddGroundedSpriteProp(Level, TEXT("Burgo_Cypress3"), TEXT("/Game/ASSETS/Textures/burgo-cypress_Sprite.burgo-cypress_Sprite"), 2460.0f, 2250.0f, 20.0f, 4.4f);

		AddFloatingDreamProp(Level, TEXT("Burgo_DreamCol"), TEXT("/Game/ASSETS/Textures/vine-column_Sprite.vine-column_Sprite"),
			FVector(3100.0f, -920.0f, 520.0f), 3.6f, 20.0f, 0.72f, 0.8f, FLinearColor(0.88f, 0.76f, 1.0f, 0.88f));
		AddFloatingDreamProp(Level, TEXT("Burgo_DreamGarg"), TEXT("/Game/ASSETS/Textures/castle-gargoyle_Sprite.castle-gargoyle_Sprite"),
			FVector(2980.0f, 1120.0f, 510.0f), 3.6f, 24.0f, 0.85f, 2.2f, FLinearColor(0.92f, 0.78f, 1.0f, 0.90f));
		AddFloatingDreamProp(Level, TEXT("Burgo_DreamKeep"), TEXT("/Game/ASSETS/Textures/castle-keep_Sprite.castle-keep_Sprite"),
			FVector(3350.0f, 2650.0f, 600.0f), 4.0f, 16.0f, 0.55f, 3.7f, FLinearColor(0.84f, 0.72f, 0.96f, 0.86f));

		return SaveLevelMap(Pkg, World, MapPath);
	}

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
		const float PlayMaxY = 4400.0f;

		// Astral Gothic Fever Dream Atmosphere (open dreamcore blood-moon sky + gothic arches instead of solid flat slab!)
		AddAtmosphere(Level, FRotator(-24.0f, -45.0f, 0.0f), FLinearColor(0.68f, 0.52f, 0.96f), 1.55f,
			FLinearColor(0.32f, 0.22f, 0.52f), 1.05f, FLinearColor(0.20f, 0.10f, 0.30f), 0.0028f, 0.88f, 0.38f);

		AddDreamcoreSkyBackdrop(Level, Assets, Assets.MatSkyCastelo, 1050.0f, 17000.0f, 8200.0f, 860.0f);
		if (Assets.MatParallaxCastle)
		{
			AddParallaxLayer(Level, Assets, TEXT("Castelo_Parallax1"), Assets.MatParallaxCastle, -3600.0f, 0.0f, 340.0f, 1280.0f, 3950.0f);
			AddParallaxLayer(Level, Assets, TEXT("Castelo_Parallax2"), Assets.MatParallaxCastle, 0.0f, 3600.0f, 340.0f, 1280.0f, 3950.0f);
			AddParallaxLayer(Level, Assets, TEXT("Castelo_Parallax3"), Assets.MatParallaxCastle, 3600.0f, 6400.0f, 340.0f, 1280.0f, 3950.0f);
		}

		AddGroundSlab(Level, Assets, TEXT("Castelo_Slab1"), -3850.0f, -1050.0f, 0.0f, Assets.MatCastleStone, Assets.MatCastleFloor);
		AddGroundSlab(Level, Assets, TEXT("Castelo_Slab2"), -780.0f, 120.0f, 60.0f, Assets.MatCastleStone, Assets.MatCastleFloor);
		AddGroundSlab(Level, Assets, TEXT("Castelo_Slab3"), 620.0f, 1620.0f, 40.0f, Assets.MatCastleStone, Assets.MatCastleFloor);
		AddGroundSlab(Level, Assets, TEXT("Castelo_Slab4"), 2150.0f, 2900.0f, 90.0f, Assets.MatCastleStone, Assets.MatCastleFloor);
		AddGroundSlab(Level, Assets, TEXT("Castelo_ThroneHall"), 3180.0f, 5850.0f, 120.0f, Assets.MatCastleStone, Assets.MatCastleFloor);

		AddInvisibleBounds(Level, Assets, PlayMinY, PlayMaxY);

		AddFloatingPlatform(Level, Assets, TEXT("Castelo_Gallery1"), -1720.0f, -1350.0f, 165.0f, Assets.MatCastleFloor);
		AddFloatingPlatform(Level, Assets, TEXT("Castelo_Gallery2"), -480.0f, -80.0f, 240.0f, Assets.MatCastleFloor);
		AddFloatingPlatform(Level, Assets, TEXT("Castelo_Gallery3"), 950.0f, 1340.0f, 225.0f, Assets.MatCastleFloor);
		AddFloatingPlatform(Level, Assets, TEXT("Castelo_VaultSecret"), 1020.0f, 1280.0f, 435.0f, Assets.MatCastleFloor);
		AddFloatingPlatform(Level, Assets, TEXT("Castelo_ThroneGal1"), 3360.0f, 3680.0f, 290.0f, Assets.MatCastleFloor);
		AddFloatingPlatform(Level, Assets, TEXT("Castelo_ThroneGal2"), 3780.0f, 4080.0f, 290.0f, Assets.MatCastleFloor);

		AddPlayerWithBounds(Level, Assets, -2120.0f, 88.0f, PlayMinY, PlayMaxY);

		AddChest(Level, TEXT("Castelo_Chest1"), -1820.0f, 0.0f, 3, false);
		AddHazard(Level, TEXT("Castelo_Spike1"), -1320.0f, 0.0f);
		AddHazard(Level, TEXT("Castelo_Spike2"), -460.0f, 60.0f);
		AddMovingPlatform(Level, Assets, TEXT("Castelo_Lift1"), 170.0f, 60.0f, FVector(0.0f, 380.0f, 0.0f), 1.40f, 0.0f, Assets.MatCastleFloor, 2.4f);
		AddCheckpoint(Level, TEXT("Castelo_Checkpoint1"), 720.0f, 40.0f);
		AddBouncePad(Level, TEXT("Castelo_Bounce1"), 1140.0f, 225.0f, 1360.0f);
		AddChest(Level, TEXT("Castelo_SecretChest"), 1150.0f, 435.0f, 5, true);
		AddHazard(Level, TEXT("Castelo_Spike3"), 1380.0f, 40.0f);
		AddMovingPlatform(Level, Assets, TEXT("Castelo_Twin1"), 1690.0f, 65.0f, FVector(0.0f, 150.0f, 85.0f), 1.55f, 0.0f, Assets.MatCastleFloor, 2.2f);
		AddMovingPlatform(Level, Assets, TEXT("Castelo_Twin2"), 1950.0f, 110.0f, FVector(0.0f, 140.0f, -65.0f), 1.55f, 2.5f, Assets.MatCastleFloor, 2.2f);
		AddCheckpoint(Level, TEXT("Castelo_Checkpoint2"), 2260.0f, 90.0f);
		AddChest(Level, TEXT("Castelo_Chest2"), 2720.0f, 90.0f, 4, true);
		AddHazard(Level, TEXT("Castelo_Spike4"), 2560.0f, 90.0f);
		AddBouncePad(Level, TEXT("Castelo_Bounce2"), 2860.0f, 90.0f, 1280.0f);
		AddHazard(Level, TEXT("Castelo_Spike5"), 3480.0f, 120.0f);
		AddHazard(Level, TEXT("Castelo_Spike6"), 3940.0f, 120.0f);
		AddChest(Level, TEXT("Castelo_ThroneChest"), 3520.0f, 290.0f, 4, false);
		AddGate(Level, Assets, TEXT("portao_vitoria_castelo"), 4240.0f, 120.0f, FName(TEXT("1-villa")), true);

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

		AddGroundedSpriteProp(Level, TEXT("Castelo_Cathedral1"), TEXT("/Game/ASSETS/Textures/castle-cathedral_Sprite.castle-cathedral_Sprite"), 2160.0f, -1550.0f, 0.0f, 4.2f);
		AddGroundedSpriteProp(Level, TEXT("Castelo_Wall1"), TEXT("/Game/ASSETS/Textures/castle-wall_Sprite.castle-wall_Sprite"), 2180.0f, -350.0f, 60.0f, 4.0f);
		AddGroundedSpriteProp(Level, TEXT("Castelo_Keep1"), TEXT("/Game/ASSETS/Textures/castle-keep_Sprite.castle-keep_Sprite"), 2180.0f, 1100.0f, 40.0f, 4.2f);
		AddGroundedSpriteProp(Level, TEXT("Castelo_Tower1"), TEXT("/Game/ASSETS/Textures/castle-tower_Sprite.castle-tower_Sprite"), 2180.0f, 2500.0f, 90.0f, 4.2f);
		AddGroundedSpriteProp(Level, TEXT("Castelo_ThroneCathedral"), TEXT("/Game/ASSETS/Textures/castle-cathedral_Sprite.castle-cathedral_Sprite"), 2220.0f, 3800.0f, 120.0f, 4.6f);
		AddGroundedSpriteProp(Level, TEXT("Castelo_RightTower"), TEXT("/Game/ASSETS/Textures/castle-tower_Sprite.castle-tower_Sprite"), 2140.0f, 4620.0f, 120.0f, 4.4f);

		AddGroundedSpriteProp(Level, TEXT("Castelo_Throne"), TEXT("/Game/ASSETS/Textures/castle-throne_Sprite.castle-throne_Sprite"), 1940.0f, 3780.0f, 120.0f, 3.6f);
		AddGroundedSpriteProp(Level, TEXT("Castelo_DecoRelic1"), TEXT("/Game/ASSETS/Textures/castle-gargoyle_Sprite.castle-gargoyle_Sprite"), 1920.0f, 3600.0f, 120.0f, 3.0f);
		AddGroundedSpriteProp(Level, TEXT("Castelo_DecoRelic2"), TEXT("/Game/ASSETS/Textures/castle-gargoyle_Sprite.castle-gargoyle_Sprite"), 1920.0f, 3960.0f, 120.0f, 3.0f);

		const float BrazierYs[] = { -2000.0f, -1200.0f, -650.0f, 20.0f, 880.0f, 1480.0f, 2400.0f, 2820.0f, 3300.0f, 3780.0f, 4140.0f };
		for (int32 i = 0; i < UE_ARRAY_COUNT(BrazierYs); ++i)
		{
			const float ZGround = (BrazierYs[i] < -1050.0f) ? 0.0f : (BrazierYs[i] < 120.0f) ? 60.0f : (BrazierYs[i] < 1620.0f) ? 40.0f : (BrazierYs[i] < 2900.0f) ? 90.0f : 120.0f;
			AddGroundedSpriteProp(Level, FString::Printf(TEXT("Castelo_Brazier_%d"), i + 1), TEXT("/Game/ASSETS/Textures/fire-brazier_Sprite.fire-brazier_Sprite"),
				1880.0f, BrazierYs[i], ZGround, 2.8f);
			AddPointLight(Level, FString::Printf(TEXT("Castelo_Torch_%d"), i + 1), FVector(1760.0f, BrazierYs[i], ZGround + 120.0f),
				FLinearColor(1.0f, 0.50f, 0.24f), 9600.0f, 560.0f);
		}
		for (int32 i = 0; i < 6; ++i)
		{
			const float Py = -1750.0f + i * 1150.0f;
			const float PZ = (Py < -1050.0f) ? 0.0f : (Py < 120.0f) ? 60.0f : (Py < 1620.0f) ? 40.0f : (Py < 2900.0f) ? 90.0f : 120.0f;
			AddGroundedSpriteProp(Level, FString::Printf(TEXT("Castelo_Pillar_%d"), i + 1),
				TEXT("/Game/ASSETS/Textures/castle-pillar_Sprite.castle-pillar_Sprite"), 2000.0f, Py, PZ, 3.8f);
		}

		// Astral Floating Gothic Arches & Ruins in the eclipsed Blood-Moon sky
		AddFloatingDreamProp(Level, TEXT("Castelo_DreamArch1"), TEXT("/Game/ASSETS/Textures/castle-arch_Sprite.castle-arch_Sprite"),
			FVector(3120.0f, -850.0f, 580.0f), 4.0f, 22.0f, 0.65f, 0.4f, FLinearColor(0.95f, 0.62f, 0.85f, 0.88f));
		AddFloatingDreamProp(Level, TEXT("Castelo_DreamTower"), TEXT("/Game/ASSETS/Textures/castle-tower_Sprite.castle-tower_Sprite"),
			FVector(3250.0f, 1450.0f, 620.0f), 4.2f, 20.0f, 0.55f, 2.1f, FLinearColor(0.90f, 0.56f, 0.82f, 0.86f));
		AddFloatingDreamProp(Level, TEXT("Castelo_DreamPillar"), TEXT("/Game/ASSETS/Textures/castle-pillar_Sprite.castle-pillar_Sprite"),
			FVector(3080.0f, 3150.0f, 590.0f), 3.8f, 18.0f, 0.78f, 4.0f, FLinearColor(0.94f, 0.64f, 0.86f, 0.88f));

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

	FLevelAssets Assets;
	Assets.CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	Assets.PlaneMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	Assets.MatGrass = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ASSETS/Textures/Grass_01-256x256_Mat.Grass_01-256x256_Mat"));
	Assets.MatBricks = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ASSETS/Textures/Bricks_17-256x256_Mat.Bricks_17-256x256_Mat"));
	Assets.MatCobble = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ASSETS/Textures/mat_cobble.mat_cobble"));
	Assets.MatCastleFloor = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ASSETS/Textures/mat_castle_floor.mat_castle_floor"));
	Assets.MatCastleStone = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ASSETS/Textures/mat_castle_stone.mat_castle_stone"));

	UTexture2D* TexSkyMenu = ImportWorldTexture(TEXT("T_DreamSky_Menu"), SkyPngDir / TEXT("T_DreamSky_Menu.png"));
	UTexture2D* TexSkyVilla = ImportWorldTexture(TEXT("T_DreamSky_Villa"), SkyPngDir / TEXT("T_DreamSky_Villa.png"));
	UTexture2D* TexSkyBurgo = ImportWorldTexture(TEXT("T_DreamSky_Burgo"), SkyPngDir / TEXT("T_DreamSky_Burgo.png"));
	UTexture2D* TexSkyCastelo = ImportWorldTexture(TEXT("T_DreamSky_Castelo"), SkyPngDir / TEXT("T_DreamSky_Castelo.png"));
	UTexture2D* TexNightTown = LoadObject<UTexture2D>(nullptr, TEXT("/Game/ASSETS/Textures/night-town-background-town.night-town-background-town"));
	UTexture2D* TexGothicCastle = LoadObject<UTexture2D>(nullptr, TEXT("/Game/ASSETS/Textures/gothic-castle-background.gothic-castle-background"));

	Assets.MatSkyMenu = CreateUnlitTextureMaterial(TEXT("M_DreamSky_Menu"), TexSkyMenu, false);
	Assets.MatSkyVilla = CreateUnlitTextureMaterial(TEXT("M_DreamSky_Villa"), TexSkyVilla, false);
	Assets.MatSkyBurgo = CreateUnlitTextureMaterial(TEXT("M_DreamSky_Burgo"), TexSkyBurgo, false);
	Assets.MatSkyCastelo = CreateUnlitTextureMaterial(TEXT("M_DreamSky_Castelo"), TexSkyCastelo, false);
	Assets.MatParallaxTown = CreateUnlitTextureMaterial(TEXT("M_Parallax_NightTown"), TexNightTown, true);
	Assets.MatParallaxCastle = CreateUnlitTextureMaterial(TEXT("M_Parallax_GothicCastle"), TexGothicCastle, true);

	Assets.CoinBP = LoadClass<AActor>(nullptr, TEXT("/Game/blueprints/coin_bp.coin_bp_C"));
	Assets.EnemyBP = LoadClass<AActor>(nullptr, TEXT("/Game/blueprints/inimigo_bp.inimigo_bp_C"));
	Assets.GateBP = LoadClass<AActor>(nullptr, TEXT("/Game/blueprints/gate_bp.gate_bp_C"));
	Assets.PlayerBP = LoadClass<AActor>(nullptr, TEXT("/Game/blueprints/ratinho_bp.ratinho_bp_C"));

	Assets.FB_Skeleton = LoadObject<UPaperFlipbook>(nullptr, TEXT("/Game/sprites/esqueleto/esqueleto_walk_fb.esqueleto_walk_fb"));
	Assets.FB_Bat = LoadObject<UPaperFlipbook>(nullptr, TEXT("/Game/sprites/morcego/morcego_fb.morcego_fb"));
	Assets.FB_Hellhound = LoadObject<UPaperFlipbook>(nullptr, TEXT("/Game/sprites/hell_hound/hell_hound_fb.hell_hound_fb"));
	Assets.FB_Ogre = LoadObject<UPaperFlipbook>(nullptr, TEXT("/Game/sprites/ogre/ogre_fb.ogre_fb"));

	if (!Assets.CubeMesh || !Assets.PlaneMesh || !Assets.CoinBP || !Assets.EnemyBP || !Assets.GateBP || !Assets.PlayerBP ||
		!Assets.MatSkyMenu || !Assets.MatSkyVilla || !Assets.MatSkyBurgo || !Assets.MatSkyCastelo)
	{
		UE_LOG(LogTemp, Error, TEXT("ProjetoBuildLevels: Missing required core assets/BPs/skies"));
		return 1;
	}

	if (!BuildMenuMap(Assets)) return 1;
	if (!BuildVillaMap(Assets)) return 1;
	if (!BuildBurgoMap(Assets)) return 1;
	if (!BuildCasteloMap(Assets)) return 1;

	UE_LOG(LogTemp, Display, TEXT("ProjetoBuildLevels: COMPLETE (stripped ghost BSP, bounded levels, grounded sprites, dreamcore skies)"));
	return 0;
}
