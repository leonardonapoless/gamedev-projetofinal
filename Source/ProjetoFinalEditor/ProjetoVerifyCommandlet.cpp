#include "ProjetoVerifyCommandlet.h"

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
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "Engine/Blueprint.h"
#include "Engine/Brush.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/Level.h"
#include "Engine/PointLight.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Game/ProjetoGameplayGameMode.h"
#include "Game/ProjetoMainMenuGameMode.h"
#include "GameFramework/Character.h"
#include "GameFramework/DefaultPhysicsVolume.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/WorldSettings.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PaperFlipbook.h"
#include "PaperSprite.h"
#include "Player/RatinhoCharacter.h"
#include "Sound/SoundBase.h"
#include "UI/ProjetoGameOverWidget.h"
#include "UI/ProjetoHUDWidget.h"
#include "UI/ProjetoMainMenuWidget.h"
#include "UI/ProjetoPauseMenuWidget.h"
#include "UI/ProjetoVictoryWidget.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"
#include "WidgetBlueprint.h"

UProjetoVerifyCommandlet::UProjetoVerifyCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
}

int32 UProjetoVerifyCommandlet::Main(const FString& Params)
{
	int32 Failures = 0;

	auto Fail = [&](const FString& Msg)
	{
		UE_LOG(LogTemp, Error, TEXT("ProjetoVerify FAIL: %s"), *Msg);
		++Failures;
	};

	FString DefaultEngineIni;
	if (!FFileHelper::LoadFileToString(DefaultEngineIni, *(FPaths::ProjectConfigDir() / TEXT("DefaultEngine.ini"))) ||
		!DefaultEngineIni.Contains(TEXT("GameInstanceClass=/Script/ProjetoFinal.ProjetoGameInstance")))
	{
		Fail(TEXT("DefaultEngine.ini missing GameInstanceClass=/Script/ProjetoFinal.ProjetoGameInstance"));
	}

	struct FExpectedBP
	{
		const TCHAR* Path;
		UClass* ParentClass;
		bool bIsUI;
	};

	const FExpectedBP ExpectedBPs[] = {
		{ TEXT("/Game/blueprints/projetil_bp.projetil_bp"), AProjetilActor::StaticClass(), false },
		{ TEXT("/Game/blueprints/efeito_morte_bp.efeito_morte_bp"), AEfeitoMorteActor::StaticClass(), false },
		{ TEXT("/Game/blueprints/coin_bp.coin_bp"), ACoinActor::StaticClass(), false },
		{ TEXT("/Game/blueprints/musica_fase_bp.musica_fase_bp"), AMusicaFaseActor::StaticClass(), false },
		{ TEXT("/Game/blueprints/sprite_depth_bp.sprite_depth_bp"), ASpriteDepthActor::StaticClass(), false },
		{ TEXT("/Game/blueprints/sprite_rotation_bp.sprite_rotation_bp"), ASpriteRotationActor::StaticClass(), false },
		{ TEXT("/Game/blueprints/ratinho_bp.ratinho_bp"), ARatinhoCharacter::StaticClass(), false },
		{ TEXT("/Game/blueprints/inimigo_bp.inimigo_bp"), AInimigoActor::StaticClass(), false },
		{ TEXT("/Game/blueprints/gate_bp.gate_bp"), AGateActor::StaticClass(), false },
		{ TEXT("/Game/blueprints/GM_MainMenu.GM_MainMenu"), AProjetoMainMenuGameMode::StaticClass(), false },
		{ TEXT("/Game/blueprints/GM_Gameplay.GM_Gameplay"), AProjetoGameplayGameMode::StaticClass(), false },
		{ TEXT("/Game/UI/WBP_MainMenu.WBP_MainMenu"), UProjetoMainMenuWidget::StaticClass(), true },
		{ TEXT("/Game/UI/WBP_HUD.WBP_HUD"), UProjetoHUDWidget::StaticClass(), true },
		{ TEXT("/Game/UI/WBP_PauseMenu.WBP_PauseMenu"), UProjetoPauseMenuWidget::StaticClass(), true },
		{ TEXT("/Game/UI/WBP_GameOver.WBP_GameOver"), UProjetoGameOverWidget::StaticClass(), true },
		{ TEXT("/Game/UI/WBP_Victory.WBP_Victory"), UProjetoVictoryWidget::StaticClass(), true },
	};

	const TArray<FString> ForbiddenSlopStrings = {
		TEXT("Vila   •   Burgo"),
		TEXT("PORTÃO SELADO"),
		TEXT("[A/D] Mover"),
		TEXT("Pressione ESC ou P"),
		TEXT("Você venceu a Vila")
	};

	// 1. Verify all 16 Blueprints compile, CDOs have valid Native components, and UI has zero slop
	for (const FExpectedBP& E : ExpectedBPs)
	{
		UBlueprint* BP = LoadObject<UBlueprint>(nullptr, E.Path);
		if (!BP)
		{
			Fail(FString::Printf(TEXT("Could not load %s"), E.Path));
			continue;
		}
		if (BP->ParentClass != E.ParentClass)
		{
			Fail(FString::Printf(TEXT("%s ParentClass=%s, expected=%s"),
				E.Path, BP->ParentClass ? *BP->ParentClass->GetName() : TEXT("None"), *E.ParentClass->GetName()));
		}

		FKismetEditorUtilities::CompileBlueprint(BP);
		if (BP->Status == BS_Error)
		{
			Fail(FString::Printf(TEXT("%s failed Blueprint compilation"), E.Path));
		}

		if (!E.bIsUI && BP->GeneratedClass && E.ParentClass)
		{
			UObject* BPCDO = BP->GeneratedClass->GetDefaultObject(false);
			UObject* ParentCDO = E.ParentClass->GetDefaultObject(false);
			if (!BPCDO || !ParentCDO)
			{
				Fail(FString::Printf(TEXT("%s missing CDO"), E.Path));
			}
			else
			{
				for (TFieldIterator<FObjectProperty> PropIt(E.ParentClass); PropIt; ++PropIt)
				{
					FObjectProperty* ObjProp = *PropIt;
					if (!ObjProp || !ObjProp->PropertyClass || !ObjProp->PropertyClass->IsChildOf(UActorComponent::StaticClass())) continue;
					UActorComponent* ParentComp = Cast<UActorComponent>(ObjProp->GetObjectPropertyValue_InContainer(ParentCDO));
					if (!IsValid(ParentComp)) continue;
					UActorComponent* Comp = Cast<UActorComponent>(ObjProp->GetObjectPropertyValue_InContainer(BPCDO));
					if (!IsValid(Comp) || Comp->IsPendingKill() || Comp->GetOuter() != BPCDO || Comp->CreationMethod != EComponentCreationMethod::Native)
					{
						Fail(FString::Printf(TEXT("%s CDO component property '%s' invalid/non-native"), E.Path, *ObjProp->GetName()));
					}
				}
			}
		}

		if (E.bIsUI)
		{
			UWidgetBlueprint* WBP = Cast<UWidgetBlueprint>(BP);
			if (!WBP || !WBP->WidgetTree)
			{
				Fail(FString::Printf(TEXT("%s missing WidgetTree"), E.Path));
				continue;
			}

			for (TFieldIterator<FObjectProperty> PropIt(E.ParentClass); PropIt; ++PropIt)
			{
				FObjectProperty* ObjProp = *PropIt;
				if (ObjProp && ObjProp->HasMetaData(TEXT("BindWidget")))
				{
					UWidget* Found = WBP->WidgetTree->FindWidget(ObjProp->GetFName());
					if (!Found || !Found->IsA(ObjProp->PropertyClass))
					{
						Fail(FString::Printf(TEXT("%s missing required BindWidget '%s'"), E.Path, *ObjProp->GetName()));
					}
				}
			}

			TArray<UWidget*> Widgets;
			WBP->WidgetTree->GetAllWidgets(Widgets);
			for (UWidget* W : Widgets)
			{
				if (UTextBlock* TB = Cast<UTextBlock>(W))
				{
					const UObject* FontObj = TB->Font.FontObject;
					if (!FontObj || !FontObj->GetPathName().StartsWith(TEXT("/Game/UI/Fonts/")))
					{
						Fail(FString::Printf(TEXT("%s TextBlock '%s' not using /Game/UI/Fonts/ (%s)"),
							E.Path, *TB->GetName(), FontObj ? *FontObj->GetPathName() : TEXT("null")));
					}
					const FString Str = TB->GetText().ToString();
					for (const FString& Bad : ForbiddenSlopStrings)
					{
						if (Str.Contains(Bad))
						{
							Fail(FString::Printf(TEXT("%s TextBlock '%s' still contains forbidden redundant text: '%s'"),
								E.Path, *TB->GetName(), *Str));
						}
					}
				}
				if (UBorder* B = Cast<UBorder>(W))
				{
					if (B->Background.DrawAs != ESlateBrushDrawType::NoDrawType && !B->Background.GetResourceObject())
					{
						Fail(FString::Printf(TEXT("%s Border '%s' uses raw untextured brush"), E.Path, *B->GetName()));
					}
					if (B->Background.DrawAs == ESlateBrushDrawType::Box)
					{
						const FMargin& M = B->Background.Margin;
						const FVector2D& Sz = B->Background.ImageSize;
						if (Sz.X < 16.0f || Sz.Y < 16.0f ||
							M.Left <= 0.0f || M.Left >= 0.48f ||
							M.Top <= 0.0f || M.Top >= 0.48f ||
							M.Right <= 0.0f || M.Right >= 0.48f ||
							M.Bottom <= 0.0f || M.Bottom >= 0.48f)
						{
							Fail(FString::Printf(TEXT("%s Border '%s' has broken 9-slice brush (Size=%.0fx%.0f Margin=%.3f,%.3f,%.3f,%.3f)"),
								E.Path, *B->GetName(), Sz.X, Sz.Y, M.Left, M.Top, M.Right, M.Bottom));
						}
					}
				}
			}

			if (WBP->GetName() == TEXT("WBP_HUD"))
			{
				if (const UUserWidget* CDO = Cast<UUserWidget>(WBP->GeneratedClass->GetDefaultObject()))
				{
					if (CDO->bHasScriptImplementedTick)
					{
						Fail(TEXT("WBP_HUD still has bHasScriptImplementedTick=true"));
					}
				}
				if (!WBP->WidgetTree->FindWidget(TEXT("Panel_SpeechBubble")) ||
					!WBP->WidgetTree->FindWidget(TEXT("Txt_SpeechBubble")) ||
					!WBP->WidgetTree->FindWidget(TEXT("Border_Coins")))
				{
					Fail(TEXT("WBP_HUD missing speech bubble or framed coin badge"));
				}
			}
		}
	}

	// 2. Verify all 4 rebuilt maps
	const TCHAR* MapPaths[] = {
		TEXT("/Game/LEVELS/0-menu"),
		TEXT("/Game/LEVELS/1-villa"),
		TEXT("/Game/LEVELS/2-burgo"),
		TEXT("/Game/LEVELS/3-castelo")
	};

	for (const TCHAR* MapPath : MapPaths)
	{
		UPackage* MapPkg = LoadPackage(nullptr, MapPath, LOAD_None);
		UWorld* World = MapPkg ? UWorld::FindWorldInPackage(MapPkg) : nullptr;
		if (!World || !World->PersistentLevel)
		{
			Fail(FString::Printf(TEXT("Failed loading map %s"), MapPath));
			continue;
		}

		const bool bIsMenu = FString(MapPath).EndsWith(TEXT("0-menu"));
		if (AWorldSettings* WS = World->GetWorldSettings())
		{
			UClass* GMClass = WS->DefaultGameMode;
			UClass* ExpectedGMBase = bIsMenu ? AProjetoMainMenuGameMode::StaticClass() : AProjetoGameplayGameMode::StaticClass();
			if (!GMClass || !GMClass->IsChildOf(ExpectedGMBase))
			{
				Fail(FString::Printf(TEXT("%s GameModeOverride invalid (%s)"), MapPath, GMClass ? *GMClass->GetName() : TEXT("null")));
			}
		}

		int32 Enemies = 0, Coins = 0, Gates = 0, Players = 0, Hazards = 0, Checkpoints = 0, MovingPlats = 0, BouncePads = 0, Crates = 0, Lights = 0, Fogs = 0, PPVs = 0;
		int32 LeftBounds = 0, RightBounds = 0, StrayBrushes = 0, SpriteRotClusters = 0, MenuMusicPlayers = 0, LegacyMenuMusic = 0;
		ARatinhoCharacter* FoundPlayer = nullptr;
		AGateActor* FoundGate = nullptr;
		AStaticMeshActor* FoundRightBound = nullptr;
		TArray<AStaticMeshActor*> AllStaticMeshes;

		for (AActor* Actor : World->PersistentLevel->Actors)
		{
			if (!IsValid(Actor)) continue;
			const FString ClassPath = Actor->GetClass()->GetPathName();

			if (Actor->GetActorLabel() == TEXT("Bound_LeftWall")) ++LeftBounds;
			else if (Actor->GetActorLabel() == TEXT("Bound_RightWall"))
			{
				++RightBounds;
				FoundRightBound = Cast<AStaticMeshActor>(Actor);
			}
			if (AStaticMeshActor* SMA = Cast<AStaticMeshActor>(Actor))
			{
				AllStaticMeshes.Add(SMA);
			}

			if (Actor->IsA<AMenuMusicPlayerActor>()) ++MenuMusicPlayers;
			if (ClassPath.Contains(TEXT("bp_mainMenuMusicPlayer"))) ++LegacyMenuMusic;

			if (Actor->IsA<ABrush>() && Actor != World->GetDefaultBrush() && !Actor->IsA<ADefaultPhysicsVolume>() && !Actor->IsA<APostProcessVolume>())
			{
				++StrayBrushes;
			}
			if (Actor->IsA<ASpriteRotationActor>())
			{
				++SpriteRotClusters;
			}

			if (Actor->IsA<APointLight>()) ++Lights;
			else if (Actor->IsA<AExponentialHeightFog>()) ++Fogs;
			else if (Actor->IsA<APostProcessVolume>()) ++PPVs;
			else if (Actor->IsA<AInimigoActor>()) ++Enemies;
			else if (Actor->IsA<ACoinActor>()) ++Coins;
			else if (AGateActor* G = Cast<AGateActor>(Actor)) { ++Gates; FoundGate = G; }
			else if (ARatinhoCharacter* P = Cast<ARatinhoCharacter>(Actor)) { ++Players; FoundPlayer = P; }
			else if (Actor->IsA<AHazardActor>()) ++Hazards;
			else if (Actor->IsA<ACheckpointActor>()) ++Checkpoints;
			else if (Actor->IsA<AMovingPlatformActor>()) ++MovingPlats;
			else if (Actor->IsA<ABouncePadActor>()) ++BouncePads;
			else if (Actor->IsA<ADestructibleCrateActor>()) ++Crates;

			if (ClassPath.StartsWith(TEXT("/Game/blueprints/")) || ClassPath.StartsWith(TEXT("/Script/ProjetoFinal.")))
			{
				USceneComponent* RootComp = Actor->GetRootComponent();
				if (!IsValid(RootComp) || RootComp->IsPendingKill() || RootComp->CreationMethod != EComponentCreationMethod::Native)
				{
					Fail(FString::Printf(TEXT("%s actor %s invalid/non-Native RootComponent"), MapPath, *Actor->GetName()));
				}
				for (TFieldIterator<FObjectProperty> PropIt(Actor->GetClass()); PropIt; ++PropIt)
				{
					FObjectProperty* ObjProp = *PropIt;
					if (!ObjProp || !ObjProp->PropertyClass || !ObjProp->PropertyClass->IsChildOf(UActorComponent::StaticClass())) continue;
					UClass* OwnerCls = ObjProp->GetOwnerClass();
					const bool bCheckProp = OwnerCls && (OwnerCls->GetOutermost()->GetName() == TEXT("/Script/ProjetoFinal") || OwnerCls == ACharacter::StaticClass());
					if (!bCheckProp) continue;
					UActorComponent* Comp = Cast<UActorComponent>(ObjProp->GetObjectPropertyValue_InContainer(Actor));
					if (!IsValid(Comp) || Comp->IsPendingKill() || Comp->GetOuter() != Actor || Comp->CreationMethod != EComponentCreationMethod::Native)
					{
						Fail(FString::Printf(TEXT("%s actor %s component '%s' invalid/non-Native"), MapPath, *Actor->GetName(), *ObjProp->GetName()));
					}
				}
			}
		}

		if (Fogs == 0 || PPVs == 0 || Lights == 0 || StrayBrushes > 0 || SpriteRotClusters > 0)
		{
			Fail(FString::Printf(TEXT("%s scene check failed (Fog=%d PPV=%d Lights=%d StrayBrushes=%d SpriteRot=%d)"),
				MapPath, Fogs, PPVs, Lights, StrayBrushes, SpriteRotClusters));
		}

		if (bIsMenu)
		{
			if (MenuMusicPlayers != 1 || LegacyMenuMusic > 0)
			{
				Fail(FString::Printf(TEXT("%s invalid menu music setup (New=%d Legacy=%d)"), MapPath, MenuMusicPlayers, LegacyMenuMusic));
			}
		}
		else
		{
			if (Players != 1 || Gates != 1 || Enemies < 6 || Coins < 10 || MovingPlats < 1 || BouncePads < 1 || Hazards < 1 || Checkpoints < 1 || Crates < 2 || LeftBounds != 1 || RightBounds != 1)
			{
				Fail(FString::Printf(TEXT("%s incomplete gameplay layout (P=%d G=%d E=%d C=%d MP=%d BP=%d H=%d CP=%d Cr=%d L=%d R=%d)"),
					MapPath, Players, Gates, Enemies, Coins, MovingPlats, BouncePads, Hazards, Checkpoints, Crates, LeftBounds, RightBounds));
			}

			// Verify Gate is strictly reachable inside player LevelMaxY and Bound_RightWall!
			if (FoundPlayer && FoundGate && FoundGate->GetRootComponent())
			{
				const FVector GateLoc = FoundGate->GetRootComponent()->GetRelativeLocation();
				if (FoundPlayer->LevelMaxY < GateLoc.Y)
				{
					Fail(FString::Printf(TEXT("%s UNREACHABLE GATE: Player LevelMaxY=%.1f < Gate.Y=%.1f"),
						MapPath, FoundPlayer->LevelMaxY, GateLoc.Y));
				}
				if (FoundRightBound && FoundRightBound->GetRootComponent())
				{
					const FVector Loc = FoundRightBound->GetRootComponent()->GetRelativeLocation();
					const FVector Scale = FoundRightBound->GetRootComponent()->GetRelativeScale3D();
					const float HalfY = FMath::Abs(Scale.Y) * 50.0f;
					const float WallMinY = Loc.Y - HalfY;
					if (WallMinY < GateLoc.Y + 40.0f)
					{
						Fail(FString::Printf(TEXT("%s UNREACHABLE GATE: Bound_RightWall MinY=%.1f blocks Gate.Y=%.1f (LocY=%.1f ScaleY=%.2f)"),
							MapPath, WallMinY, GateLoc.Y, Loc.Y, Scale.Y));
					}
				}
			}
		}

		UE_LOG(LogTemp, Display, TEXT("ProjetoVerify: Verified %s (E=%d C=%d MP=%d BP=%d H=%d CP=%d Cr=%d Lights=%d)"),
			MapPath, Enemies, Coins, MovingPlats, BouncePads, Hazards, Checkpoints, Crates, Lights);
	}

	if (Failures > 0)
	{
		UE_LOG(LogTemp, Error, TEXT("ProjetoVerify: FAILED with %d error(s)"), Failures);
		return 1;
	}

	UE_LOG(LogTemp, Display, TEXT("ProjetoVerify: ALL CHECKS PASSED (16 Blueprints, 5 Anti-Slop Widgets, 4 Overhauled Maps)"));
	return 0;
}