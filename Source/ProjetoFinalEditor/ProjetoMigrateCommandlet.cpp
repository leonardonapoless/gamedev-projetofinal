#include "ProjetoMigrateCommandlet.h"

#include "Actors/CoinActor.h"
#include "Actors/EfeitoMorteActor.h"
#include "Actors/GateActor.h"
#include "Actors/InimigoActor.h"
#include "Actors/MusicaFaseActor.h"
#include "Actors/ProjetilActor.h"
#include "Actors/SpriteDepthActor.h"
#include "Actors/SpriteRotationActor.h"
#include "Blueprint/UserWidget.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "Engine/Blueprint.h"
#include "Engine/Level.h"
#include "Engine/SCS_Node.h"
#include "Engine/SimpleConstructionScript.h"
#include "Engine/World.h"
#include "Game/ProjetoGameplayGameMode.h"
#include "Game/ProjetoMainMenuGameMode.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/WorldSettings.h"
#include "K2Node_FunctionEntry.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"
#include "PaperSprite.h"
#include "Player/RatinhoCharacter.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Sound/SoundBase.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"

namespace
{
	const FString InspectionJsonPath = TEXT("/Users/leonardonapoles/.gemini/antigravity/brain/9d47c8e3-e744-4768-b930-131d878d4057/scratch/pristine_actors.json");

	bool ReadVecObj(const TSharedPtr<FJsonObject>& Obj, FVector& OutVec)
	{
		if (!Obj.IsValid())
		{
			return false;
		}
		double X = 0.0, Y = 0.0, Z = 0.0;
		if (Obj->TryGetNumberField(TEXT("x"), X) && Obj->TryGetNumberField(TEXT("y"), Y) && Obj->TryGetNumberField(TEXT("z"), Z))
		{
			OutVec = FVector(static_cast<float>(X), static_cast<float>(Y), static_cast<float>(Z));
			return true;
		}
		return false;
	}

	bool ReadRotObj(const TSharedPtr<FJsonObject>& Obj, FRotator& OutRot)
	{
		if (!Obj.IsValid())
		{
			return false;
		}
		double P = 0.0, Y = 0.0, R = 0.0;
		if (Obj->TryGetNumberField(TEXT("pitch"), P) && Obj->TryGetNumberField(TEXT("yaw"), Y) && Obj->TryGetNumberField(TEXT("roll"), R))
		{
			OutRot = FRotator(static_cast<float>(P), static_cast<float>(Y), static_cast<float>(R));
			return true;
		}
		return false;
	}

	void ClearGraphKeepEntry(UEdGraph* Graph, bool bKeepFunctionEntry)
	{
		if (!Graph)
		{
			return;
		}
		TArray<UEdGraphNode*> NodesCopy = Graph->Nodes;
		for (UEdGraphNode* Node : NodesCopy)
		{
			if (!Node)
			{
				continue;
			}
			if (bKeepFunctionEntry && Node->IsA<UK2Node_FunctionEntry>())
			{
				continue;
			}
			Graph->RemoveNode(Node);
		}
	}

	bool FixupBlueprintCDOComponentPointers(UBlueprint* BP);

	bool MigrateSingleBlueprint(const FString& AssetPath, UClass* TargetCppClass)
	{
		UBlueprint* BP = LoadObject<UBlueprint>(nullptr, *AssetPath);
		if (!BP)
		{
			UE_LOG(LogTemp, Error, TEXT("ProjetoMigrate: Failed to load Blueprint %s"), *AssetPath);
			return false;
		}

		BP->Modify();

		// 1. Clear EventGraph nodes and extra Blueprint functions
		for (UEdGraph* Graph : BP->UbergraphPages)
		{
			ClearGraphKeepEntry(Graph, false);
		}

		TArray<UEdGraph*> FuncGraphsCopy = BP->FunctionGraphs;
		for (UEdGraph* FuncGraph : FuncGraphsCopy)
		{
			if (!FuncGraph)
			{
				continue;
			}
			if (FuncGraph->GetFName() == UEdGraphSchema_K2::FN_UserConstructionScript)
			{
				ClearGraphKeepEntry(FuncGraph, true);
			}
			else
			{
				BP->FunctionGraphs.Remove(FuncGraph);
			}
		}

		// 2. Remove superseded Blueprint variables and reparent to C++ first so ValidateSceneRootNodes sees native RootComponent
		BP->NewVariables.Empty();
		BP->ParentClass = TargetCppClass;

		// 3. Remove superseded SCS component templates (C++ CreateDefaultSubobject owns them now)
		if (USimpleConstructionScript* SCS = BP->SimpleConstructionScript)
		{
			SCS->Modify();
			TArray<USCS_Node*> AllNodes = SCS->GetAllNodes();
			for (USCS_Node* Node : AllNodes)
			{
				if (!Node) continue;
				while (Node->GetChildNodes().Num() > 0)
				{
					Node->RemoveChildNodeAt(0, true);
				}
			}
			TArray<USCS_Node*> RootNodesCopy = SCS->GetRootNodes();
			for (USCS_Node* RootNode : RootNodesCopy)
			{
				if (RootNode)
				{
					SCS->RemoveNode(RootNode, false);
				}
			}
		}

		FBlueprintEditorUtils::RefreshAllNodes(BP);
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);

		FKismetEditorUtilities::CompileBlueprint(BP);
		if (BP->Status == BS_Error)
		{
			UE_LOG(LogTemp, Error, TEXT("ProjetoMigrate: Compile failed for %s"), *AssetPath);
			return false;
		}

		return FixupBlueprintCDOComponentPointers(BP);
	}

	bool FixupBlueprintCDOComponentPointers(UBlueprint* BP)
	{
		if (!BP || !BP->GeneratedClass || !BP->ParentClass)
		{
			return false;
		}

		UObject* BPCDO = BP->GeneratedClass->GetDefaultObject(false);
		UObject* ParentCDO = BP->ParentClass->GetDefaultObject(false);
		if (!BPCDO || !ParentCDO)
		{
			return false;
		}

		for (TFieldIterator<FObjectProperty> PropIt(BP->ParentClass); PropIt; ++PropIt)
		{
			FObjectProperty* ObjProp = *PropIt;
			if (!ObjProp || !ObjProp->PropertyClass || !ObjProp->PropertyClass->IsChildOf(UActorComponent::StaticClass()))
			{
				continue;
			}

			UActorComponent* ParentComp = Cast<UActorComponent>(ObjProp->GetObjectPropertyValue_InContainer(ParentCDO));
			if (!IsValid(ParentComp))
			{
				continue;
			}

			UActorComponent* CurComp = Cast<UActorComponent>(ObjProp->GetObjectPropertyValue_InContainer(BPCDO));
			if (!IsValid(CurComp) || CurComp->GetOuter() != BPCDO || CurComp->CreationMethod != EComponentCreationMethod::Native)
			{
				UActorComponent* NativeSubobj = Cast<UActorComponent>(BPCDO->GetDefaultSubobjectByName(ParentComp->GetFName()));
				if (!IsValid(NativeSubobj) || !NativeSubobj->IsA(ObjProp->PropertyClass) || NativeSubobj->CreationMethod != EComponentCreationMethod::Native)
				{
					UE_LOG(LogTemp, Error, TEXT("ProjetoMigrate: Missing native subobject '%s' on %s CDO"),
						*ParentComp->GetName(), *BP->GetName());
					return false;
				}
				ObjProp->SetObjectPropertyValue_InContainer(BPCDO, NativeSubobj);
				UE_LOG(LogTemp, Display, TEXT("ProjetoMigrate: Restored CDO component pointer %s.%s -> %s"),
					*BP->GetName(), *ObjProp->GetName(), *NativeSubobj->GetName());
			}
		}

		if (AActor* ActorBPCDO = Cast<AActor>(BPCDO))
		{
			if (AActor* ActorParentCDO = Cast<AActor>(ParentCDO))
			{
				if (USceneComponent* ParentRoot = ActorParentCDO->GetRootComponent())
				{
					USceneComponent* NativeRoot = Cast<USceneComponent>(BPCDO->GetDefaultSubobjectByName(ParentRoot->GetFName()));
					if (!IsValid(NativeRoot))
					{
						UE_LOG(LogTemp, Error, TEXT("ProjetoMigrate: Missing native RootComponent '%s' on %s CDO"),
							*ParentRoot->GetName(), *BP->GetName());
						return false;
					}
					if (ActorBPCDO->GetRootComponent() != NativeRoot)
					{
						ActorBPCDO->SetRootComponent(NativeRoot);
					}
				}
			}
		}

		BPCDO->MarkPackageDirty();
		return true;
	}

	bool SaveAssetPackage(UObject* Asset)
	{
		if (!Asset)
		{
			return false;
		}
		UPackage* Pkg = Asset->GetOutermost();
		FString Filename;
		if (!FPackageName::TryConvertLongPackageNameToFilename(Pkg->GetName(), Filename, FPackageName::GetAssetPackageExtension()))
		{
			UE_LOG(LogTemp, Error, TEXT("ProjetoMigrate: Could not resolve filename for %s"), *Pkg->GetName());
			return false;
		}
		Pkg->MarkPackageDirty();
		return UPackage::SavePackage(Pkg, Asset, RF_Public | RF_Standalone, *Filename, GError, nullptr, false, true, SAVE_NoError);
	}

	template<typename TAsset>
	TAsset* LoadAssetFromExportString(const FString& ExportedStr)
	{
		if (ExportedStr.IsEmpty() || ExportedStr == TEXT("None"))
		{
			return nullptr;
		}
		FString Path = ExportedStr;
		int32 QuoteStart = INDEX_NONE;
		if (Path.FindChar(TEXT('\''), QuoteStart))
		{
			int32 QuoteEnd = INDEX_NONE;
			if (Path.FindLastChar(TEXT('\''), QuoteEnd) && QuoteEnd > QuoteStart)
			{
				Path = Path.Mid(QuoteStart + 1, QuoteEnd - QuoteStart - 1);
			}
		}
		return LoadObject<TAsset>(nullptr, *Path);
	}

	bool ParseExportBool(const FString& Val)
	{
		return Val.Equals(TEXT("True"), ESearchCase::IgnoreCase) || Val.Equals(TEXT("1"));
	}

	bool ApplySavedPropsToActor(AActor* Actor, const TSharedPtr<FJsonObject>& OwnProps)
	{
		if (!Actor || !OwnProps.IsValid())
		{
			return false;
		}

		if (ACoinActor* Coin = Cast<ACoinActor>(Actor))
		{
			FString Str;
			if (OwnProps->TryGetStringField(TEXT("value"), Str) && !Str.IsEmpty())
			{
				// C++ Value is protected, set via reflection property
				if (FIntProperty* Prop = FindFProperty<FIntProperty>(ACoinActor::StaticClass(), TEXT("Value")))
				{
					Prop->SetPropertyValue_InContainer(Coin, FCString::Atoi(*Str));
				}
			}
			if (OwnProps->TryGetStringField(TEXT("SomMoeda"), Str))
			{
				if (USoundBase* SFX = LoadAssetFromExportString<USoundBase>(Str))
				{
					if (FObjectProperty* Prop = FindFProperty<FObjectProperty>(ACoinActor::StaticClass(), TEXT("SomMoeda")))
					{
						Prop->SetObjectPropertyValue_InContainer(Coin, SFX);
					}
				}
			}
			return true;
		}

		if (AMusicaFaseActor* Music = Cast<AMusicaFaseActor>(Actor))
		{
			FString Str;
			if (OwnProps->TryGetStringField(TEXT("TrilhaSonora"), Str))
			{
				if (USoundBase* Track = LoadAssetFromExportString<USoundBase>(Str))
				{
					Music->TrilhaSonora = Track;
				}
			}
			if (OwnProps->TryGetStringField(TEXT("Volume"), Str) && !Str.IsEmpty())
			{
				Music->Volume = FCString::Atof(*Str);
			}
			return true;
		}

		if (ASpriteDepthActor* Depth = Cast<ASpriteDepthActor>(Actor))
		{
			FString Str;
			if (OwnProps->TryGetStringField(TEXT("depth quantity"), Str) && !Str.IsEmpty())
			{
				Depth->DepthQuantity = FCString::Atoi(*Str);
			}
			if (OwnProps->TryGetStringField(TEXT("depth distance"), Str) && !Str.IsEmpty())
			{
				Depth->DepthDistance = FCString::Atof(*Str);
			}
			if (OwnProps->TryGetStringField(TEXT("sprite"), Str))
			{
				if (UPaperSprite* Spr = LoadAssetFromExportString<UPaperSprite>(Str))
				{
					Depth->Sprite = Spr;
				}
			}
			return true;
		}

		if (ASpriteRotationActor* Rot = Cast<ASpriteRotationActor>(Actor))
		{
			FString Str;
			if (OwnProps->TryGetStringField(TEXT("rotation quantity"), Str) && !Str.IsEmpty())
			{
				Rot->RotationQuantity = FCString::Atoi(*Str);
			}
			if (OwnProps->TryGetStringField(TEXT("sprite"), Str))
			{
				if (UPaperSprite* Spr = LoadAssetFromExportString<UPaperSprite>(Str))
				{
					Rot->Sprite = Spr;
				}
			}
			return true;
		}

		if (AGateActor* Gate = Cast<AGateActor>(Actor))
		{
			FString Str;
			if (OwnProps->TryGetStringField(TEXT("proximo_nivel"), Str) && !Str.IsEmpty() && Str != TEXT("None"))
			{
				Gate->ProximoNivel = FName(*Str);
			}
			if (OwnProps->TryGetStringField(TEXT("moedas_necessarias"), Str) && !Str.IsEmpty())
			{
				Gate->MoedasNecessarias = FCString::Atoi(*Str);
			}
			if (OwnProps->TryGetStringField(TEXT("ultimo_nivel"), Str))
			{
				Gate->bUltimoNivel = ParseExportBool(Str);
			}
			if (OwnProps->TryGetStringField(TEXT("SomVitoria"), Str))
			{
				if (USoundBase* SFX = LoadAssetFromExportString<USoundBase>(Str))
				{
					Gate->SomVitoria = SFX;
				}
			}
			return true;
		}

		if (AInimigoActor* Enemy = Cast<AInimigoActor>(Actor))
		{
			FString Str;
			if (OwnProps->TryGetStringField(TEXT("flipbook_inimigo"), Str))
			{
				if (UPaperFlipbook* FB = LoadAssetFromExportString<UPaperFlipbook>(Str))
				{
					Enemy->FlipbookInimigo = FB;
				}
			}
			if (OwnProps->TryGetStringField(TEXT("voando"), Str))
			{
				Enemy->bVoando = ParseExportBool(Str);
			}
			if (OwnProps->TryGetStringField(TEXT("velocidade"), Str) && !Str.IsEmpty())
			{
				Enemy->Velocidade = FCString::Atof(*Str);
			}
			if (OwnProps->TryGetStringField(TEXT("distancia_patrulha"), Str) && !Str.IsEmpty())
			{
				Enemy->DistanciaPatrulha = FCString::Atof(*Str);
			}
			if (OwnProps->TryGetStringField(TEXT("vida"), Str) && !Str.IsEmpty())
			{
				Enemy->Vida = FCString::Atoi(*Str);
			}
			if (OwnProps->TryGetStringField(TEXT("sprite_olha_esquerda"), Str))
			{
				Enemy->bSpriteOlhaEsquerda = ParseExportBool(Str);
			}
			if (OwnProps->TryGetStringField(TEXT("SomHit"), Str))
			{
				if (USoundBase* SFX = LoadAssetFromExportString<USoundBase>(Str))
				{
					Enemy->SomHit = SFX;
				}
			}
			if (OwnProps->TryGetStringField(TEXT("SomMorte"), Str))
			{
				if (USoundBase* SFX = LoadAssetFromExportString<USoundBase>(Str))
				{
					Enemy->SomMorte = SFX;
				}
			}
			if (Enemy->FlipbookInimigo1)
			{
				if (IsValid(Enemy->FlipbookInimigo))
				{
					Enemy->FlipbookInimigo1->SetFlipbook(Enemy->FlipbookInimigo);
				}
				Enemy->FlipbookInimigo1->SetRelativeRotation(FRotator(0.0f, Enemy->bSpriteOlhaEsquerda ? -90.0f : 90.0f, 0.0f));
			}
			return true;
		}

		if (ARatinhoCharacter* Player = Cast<ARatinhoCharacter>(Actor))
		{
			FString Str;
			if (OwnProps->TryGetStringField(TEXT("SomPulo"), Str))
			{
				if (USoundBase* SFX = LoadAssetFromExportString<USoundBase>(Str))
				{
					Player->SomPulo = SFX;
				}
			}
			if (OwnProps->TryGetStringField(TEXT("SomSlide"), Str))
			{
				if (USoundBase* SFX = LoadAssetFromExportString<USoundBase>(Str))
				{
					Player->SomSlide = SFX;
				}
			}
			if (OwnProps->TryGetStringField(TEXT("SomTiro"), Str))
			{
				if (USoundBase* SFX = LoadAssetFromExportString<USoundBase>(Str))
				{
					Player->SomTiro = SFX;
				}
			}
			if (OwnProps->TryGetStringField(TEXT("SomMorte"), Str))
			{
				if (USoundBase* SFX = LoadAssetFromExportString<USoundBase>(Str))
				{
					Player->SomMorte = SFX;
				}
			}
			return true;
		}

		return false;
	}
}

UProjetoMigrateCommandlet::UProjetoMigrateCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
}

int32 UProjetoMigrateCommandlet::Main(const FString& Params)
{
	FString JsonStr;
	if (!FFileHelper::LoadFileToString(JsonStr, *InspectionJsonPath))
	{
		UE_LOG(LogTemp, Error, TEXT("ProjetoMigrate: Failed to read %s"), *InspectionJsonPath);
		return 1;
	}

	TSharedPtr<FJsonObject> RootObj;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonStr);
	if (!FJsonSerializer::Deserialize(Reader, RootObj) || !RootObj.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT("ProjetoMigrate: Failed to parse inspection JSON"));
		return 1;
	}

	// Step 1: Reparent all 11 Gameplay Blueprints in dependency order
	struct FMigrationEntry
	{
		const TCHAR* AssetPath;
		UClass* ParentClass;
	};
	const FMigrationEntry Entries[] = {
		{ TEXT("/Game/blueprints/projetil_bp.projetil_bp"), AProjetilActor::StaticClass() },
		{ TEXT("/Game/blueprints/efeito_morte_bp.efeito_morte_bp"), AEfeitoMorteActor::StaticClass() },
		{ TEXT("/Game/blueprints/coin_bp.coin_bp"), ACoinActor::StaticClass() },
		{ TEXT("/Game/blueprints/musica_fase_bp.musica_fase_bp"), AMusicaFaseActor::StaticClass() },
		{ TEXT("/Game/blueprints/sprite_depth_bp.sprite_depth_bp"), ASpriteDepthActor::StaticClass() },
		{ TEXT("/Game/blueprints/sprite_rotation_bp.sprite_rotation_bp"), ASpriteRotationActor::StaticClass() },
		{ TEXT("/Game/blueprints/ratinho_bp.ratinho_bp"), ARatinhoCharacter::StaticClass() },
		{ TEXT("/Game/blueprints/inimigo_bp.inimigo_bp"), AInimigoActor::StaticClass() },
		{ TEXT("/Game/blueprints/gate_bp.gate_bp"), AGateActor::StaticClass() },
		{ TEXT("/Game/blueprints/GM_MainMenu.GM_MainMenu"), AProjetoMainMenuGameMode::StaticClass() },
		{ TEXT("/Game/blueprints/GM_Gameplay.GM_Gameplay"), AProjetoGameplayGameMode::StaticClass() },
	};

	for (const FMigrationEntry& Entry : Entries)
	{
		if (!MigrateSingleBlueprint(Entry.AssetPath, Entry.ParentClass))
		{
			return 1;
		}
		UE_LOG(LogTemp, Display, TEXT("ProjetoMigrate: Reparented & compiled %s -> %s"), Entry.AssetPath, *Entry.ParentClass->GetName());
	}

	// Wire Blueprint class references cleanly on CDOs
	if (UBlueprint* RatinhoBP = LoadObject<UBlueprint>(nullptr, TEXT("/Game/blueprints/ratinho_bp.ratinho_bp")))
	{
		if (ARatinhoCharacter* CDO = Cast<ARatinhoCharacter>(RatinhoBP->GeneratedClass->GetDefaultObject()))
		{
			if (UClass* ProjBPClass = LoadClass<AProjetilActor>(nullptr, TEXT("/Game/blueprints/projetil_bp.projetil_bp_C")))
			{
				CDO->ProjetilClass = ProjBPClass;
			}
			CDO->HUDWidgetClass = LoadClass<UUserWidget>(nullptr, TEXT("/Game/UI/WBP_HUD.WBP_HUD_C"));
			CDO->PauseWidgetClass = LoadClass<UUserWidget>(nullptr, TEXT("/Game/UI/WBP_PauseMenu.WBP_PauseMenu_C"));
			CDO->GameOverWidgetClass = LoadClass<UUserWidget>(nullptr, TEXT("/Game/UI/WBP_GameOver.WBP_GameOver_C"));
		}
		FKismetEditorUtilities::CompileBlueprint(RatinhoBP);
		if (!FixupBlueprintCDOComponentPointers(RatinhoBP))
		{
			return 1;
		}
	}

	if (UBlueprint* InimigoBP = LoadObject<UBlueprint>(nullptr, TEXT("/Game/blueprints/inimigo_bp.inimigo_bp")))
	{
		if (AInimigoActor* CDO = Cast<AInimigoActor>(InimigoBP->GeneratedClass->GetDefaultObject()))
		{
			if (UClass* DeathFXClass = LoadClass<AEfeitoMorteActor>(nullptr, TEXT("/Game/blueprints/efeito_morte_bp.efeito_morte_bp_C")))
			{
				CDO->EfeitoMorteClass = DeathFXClass;
			}
		}
		FKismetEditorUtilities::CompileBlueprint(InimigoBP);
		if (!FixupBlueprintCDOComponentPointers(InimigoBP))
		{
			return 1;
		}
	}

	if (UBlueprint* GateBP = LoadObject<UBlueprint>(nullptr, TEXT("/Game/blueprints/gate_bp.gate_bp")))
	{
		if (AGateActor* CDO = Cast<AGateActor>(GateBP->GeneratedClass->GetDefaultObject()))
		{
			CDO->VictoryWidgetClass = LoadClass<UUserWidget>(nullptr, TEXT("/Game/UI/WBP_Victory.WBP_Victory_C"));
		}
		FKismetEditorUtilities::CompileBlueprint(GateBP);
		if (!FixupBlueprintCDOComponentPointers(GateBP))
		{
			return 1;
		}
	}

	// Save all 11 Blueprints
	for (const FMigrationEntry& Entry : Entries)
	{
		UBlueprint* BP = LoadObject<UBlueprint>(nullptr, Entry.AssetPath);
		if (!BP || BP->Status == BS_Error || !SaveAssetPackage(BP))
		{
			UE_LOG(LogTemp, Error, TEXT("ProjetoMigrate: Failed saving %s"), Entry.AssetPath);
			return 1;
		}
	}

	// Step 2: Restore all placed actor instance properties in all 4 maps
	const TArray<TSharedPtr<FJsonValue>>* MapsArr = nullptr;
	if (!RootObj->TryGetArrayField(TEXT("maps"), MapsArr) || !MapsArr)
	{
		UE_LOG(LogTemp, Error, TEXT("ProjetoMigrate: No maps array in inspection JSON"));
		return 1;
	}

	for (const TSharedPtr<FJsonValue>& MapVal : *MapsArr)
	{
		TSharedPtr<FJsonObject> MapObj = MapVal->AsObject();
		if (!MapObj.IsValid()) continue;

		FString MapPath;
		MapObj->TryGetStringField(TEXT("mapPath"), MapPath);

		FString MapFilename;
		if (!FPackageName::TryConvertLongPackageNameToFilename(MapPath, MapFilename, FPackageName::GetMapPackageExtension()))
		{
			UE_LOG(LogTemp, Error, TEXT("ProjetoMigrate: Cannot resolve map path %s"), *MapPath);
			return 1;
		}

		UPackage* MapPkg = LoadPackage(nullptr, *MapPath, LOAD_None);
		UWorld* World = MapPkg ? UWorld::FindWorldInPackage(MapPkg) : nullptr;
		if (!World || !World->PersistentLevel)
		{
			UE_LOG(LogTemp, Error, TEXT("ProjetoMigrate: Failed loading UWorld %s"), *MapPath);
			return 1;
		}

		ULevel* Level = World->PersistentLevel;

		// Collect and remove all existing /Game/blueprints/ actors (leaving non-/Game/blueprints/ actors untouched)
		TArray<AActor*> OldBPActors;
		for (AActor* Actor : Level->Actors)
		{
			if (!Actor) continue;
			if (Actor->GetClass()->GetPathName().StartsWith(TEXT("/Game/blueprints/")))
			{
				OldBPActors.Add(Actor);
			}
		}
		for (AActor* OldActor : OldBPActors)
		{
			Level->Actors.Remove(OldActor);
			Level->ActorsForGC.Remove(OldActor);
			OldActor->Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors | REN_NonTransactional | REN_ForceNoResetLoaders);
			OldActor->MarkPendingKill();
		}

		int32 RespawnedCount = 0;
		const TArray<TSharedPtr<FJsonValue>>* ActorsArr = nullptr;
		if (MapObj->TryGetArrayField(TEXT("actors"), ActorsArr) && ActorsArr)
		{
			for (const TSharedPtr<FJsonValue>& ActorVal : *ActorsArr)
			{
				TSharedPtr<FJsonObject> AObj = ActorVal->AsObject();
				if (!AObj.IsValid()) continue;

				FString ClassPath;
				AObj->TryGetStringField(TEXT("classPath"), ClassPath);
				if (!ClassPath.StartsWith(TEXT("/Game/blueprints/")))
				{
					continue;
				}

				FString ActorName;
				AObj->TryGetStringField(TEXT("name"), ActorName);

				UClass* BPClass = LoadClass<AActor>(nullptr, *ClassPath);
				if (!BPClass)
				{
					UE_LOG(LogTemp, Error, TEXT("ProjetoMigrate: Failed loading class %s for %s in %s"), *ClassPath, *ActorName, *MapPath);
					return 1;
				}

				AActor* NewActor = NewObject<AActor>(Level, BPClass, FName(*ActorName), RF_Transactional);
				if (!NewActor)
				{
					UE_LOG(LogTemp, Error, TEXT("ProjetoMigrate: Failed instantiating %s (%s) in %s"), *ActorName, *ClassPath, *MapPath);
					return 1;
				}
				Level->Actors.Add(NewActor);
				Level->ActorsForGC.Add(NewActor);

				// Restore RootComponent relative transform
				USceneComponent* RootComp = NewActor->GetRootComponent();
				if (IsValid(RootComp))
				{
					const TSharedPtr<FJsonObject>* VecObjPtr = nullptr;
					FVector Loc = FVector::ZeroVector;
					if (AObj->TryGetObjectField(TEXT("rootLocation"), VecObjPtr) && VecObjPtr && ReadVecObj(*VecObjPtr, Loc))
					{
						RootComp->SetRelativeLocation(Loc);
					}
					const TSharedPtr<FJsonObject>* RotObjPtr = nullptr;
					FRotator Rot = FRotator::ZeroRotator;
					if (AObj->TryGetObjectField(TEXT("rootRotation"), RotObjPtr) && RotObjPtr && ReadRotObj(*RotObjPtr, Rot))
					{
						RootComp->SetRelativeRotation(Rot);
					}
					const TSharedPtr<FJsonObject>* ScaleObjPtr = nullptr;
					FVector Scale = FVector::OneVector;
					if (AObj->TryGetObjectField(TEXT("rootScale"), ScaleObjPtr) && ScaleObjPtr && ReadVecObj(*ScaleObjPtr, Scale))
					{
						RootComp->SetRelativeScale3D(Scale);
					}
				}

				// Restore label, folder path, tags
				FString ActorLabel;
				if (AObj->TryGetStringField(TEXT("label"), ActorLabel) && !ActorLabel.IsEmpty())
				{
					NewActor->SetActorLabel(ActorLabel, false);
				}
				FString FolderPath;
				if (AObj->TryGetStringField(TEXT("folderPath"), FolderPath) && !FolderPath.IsEmpty() && FolderPath != TEXT("None"))
				{
					NewActor->SetFolderPath(FName(*FolderPath));
				}
				const TArray<TSharedPtr<FJsonValue>>* TagsArr = nullptr;
				if (AObj->TryGetArrayField(TEXT("tags"), TagsArr) && TagsArr)
				{
					for (const TSharedPtr<FJsonValue>& TagVal : *TagsArr)
					{
						FString TagStr;
						if (TagVal->TryGetString(TagStr) && !TagStr.IsEmpty())
						{
							NewActor->Tags.Add(FName(*TagStr));
						}
					}
				}

				// Restore ownClassProps
				const TSharedPtr<FJsonObject>* OwnPropsPtr = nullptr;
				if (AObj->TryGetObjectField(TEXT("ownClassProps"), OwnPropsPtr) && OwnPropsPtr)
				{
					ApplySavedPropsToActor(NewActor, *OwnPropsPtr);
				}

				// Apply saved componentOverrides onto matching native child components
				const TArray<TSharedPtr<FJsonValue>>* OverridesArr = nullptr;
				if (AObj->TryGetArrayField(TEXT("componentOverrides"), OverridesArr) && OverridesArr)
				{
					TInlineComponentArray<USceneComponent*> ChildComps;
					NewActor->GetComponents(ChildComps);
					for (const TSharedPtr<FJsonValue>& OvVal : *OverridesArr)
					{
						TSharedPtr<FJsonObject> OvObj = OvVal->AsObject();
						if (!OvObj.IsValid()) continue;

						FString OvName;
						if (!OvObj->TryGetStringField(TEXT("name"), OvName)) continue;

						USceneComponent* TargetComp = nullptr;
						for (USceneComponent* C : ChildComps)
						{
							if (C && C->GetName() == OvName)
							{
								TargetComp = C;
								break;
							}
						}
						if (!TargetComp) continue;

						const TSharedPtr<FJsonObject>* TmpObjPtr = nullptr;
						FVector TmpVec;
						FRotator TmpRot;
						if (OvObj->TryGetObjectField(TEXT("loc"), TmpObjPtr) && TmpObjPtr && ReadVecObj(*TmpObjPtr, TmpVec))
						{
							TargetComp->SetRelativeLocation(TmpVec);
						}
						if (OvObj->TryGetObjectField(TEXT("rot"), TmpObjPtr) && TmpObjPtr && ReadRotObj(*TmpObjPtr, TmpRot))
						{
							TargetComp->SetRelativeRotation(TmpRot);
						}
						if (OvObj->TryGetObjectField(TEXT("scale"), TmpObjPtr) && TmpObjPtr && ReadVecObj(*TmpObjPtr, TmpVec))
						{
							TargetComp->SetRelativeScale3D(TmpVec);
						}
						if (UBoxComponent* BoxComp = Cast<UBoxComponent>(TargetComp))
						{
							if (OvObj->TryGetObjectField(TEXT("boxExtent"), TmpObjPtr) && TmpObjPtr && ReadVecObj(*TmpObjPtr, TmpVec))
							{
								BoxComp->SetBoxExtent(TmpVec, false);
							}
						}
						if (USphereComponent* SphereComp = Cast<USphereComponent>(TargetComp))
						{
							double Radius = 0.0;
							if (OvObj->TryGetNumberField(TEXT("sphereRadius"), Radius))
							{
								SphereComp->SetSphereRadius(static_cast<float>(Radius), false);
							}
						}
					}
				}

				// Immediately verify RootComponent & every native C++ UActorComponent* UPROPERTY
				if (!IsValid(NewActor->GetRootComponent()) || NewActor->GetRootComponent()->CreationMethod != EComponentCreationMethod::Native)
				{
					UE_LOG(LogTemp, Error, TEXT("ProjetoMigrate: Invalid RootComponent on respawned %s in %s"), *ActorName, *MapPath);
					return 1;
				}
				for (TFieldIterator<FObjectProperty> PropIt(BPClass); PropIt; ++PropIt)
				{
					FObjectProperty* ObjProp = *PropIt;
					if (!ObjProp || !ObjProp->PropertyClass || !ObjProp->PropertyClass->IsChildOf(UActorComponent::StaticClass()))
					{
						continue;
					}
					UClass* OwnerCls = ObjProp->GetOwnerClass();
					const bool bCheckProp = OwnerCls && (OwnerCls->GetOutermost()->GetName() == TEXT("/Script/ProjetoFinal") || OwnerCls == ACharacter::StaticClass());
					if (!bCheckProp)
					{
						continue;
					}
					UActorComponent* Comp = Cast<UActorComponent>(ObjProp->GetObjectPropertyValue_InContainer(NewActor));
					if (!IsValid(Comp) || Comp->CreationMethod != EComponentCreationMethod::Native)
					{
						UActorComponent* CDOComp = Cast<UActorComponent>(ObjProp->GetObjectPropertyValue_InContainer(BPClass->GetDefaultObject()));
						UE_LOG(LogTemp, Error, TEXT("ProjetoMigrate: Component property '%s' invalid/non-native on %s in %s | Comp=%s PendingKill=%d Method=%d | CDOComp=%s Method=%d | Root=%s"),
							*ObjProp->GetName(), *ActorName, *MapPath,
							Comp ? *Comp->GetPathName() : TEXT("nullptr"),
							Comp ? Comp->IsPendingKill() : -1,
							Comp ? static_cast<int32>(Comp->CreationMethod) : -1,
							CDOComp ? *CDOComp->GetPathName() : TEXT("nullptr"),
							CDOComp ? static_cast<int32>(CDOComp->CreationMethod) : -1,
							NewActor->GetRootComponent() ? *NewActor->GetRootComponent()->GetPathName() : TEXT("nullptr"));
						return 1;
					}
				}

				NewActor->MarkPackageDirty();
				++RespawnedCount;
			}
		}

		// Verify WorldSettings DefaultGameMode matches expected map GameMode
		if (AWorldSettings* WS = World->GetWorldSettings())
		{
			UClass* GMClass = WS->DefaultGameMode;
			const bool bIsMenu = MapPath.EndsWith(TEXT("0-menu"));
			UClass* ExpectedGMBase = bIsMenu ? AProjetoMainMenuGameMode::StaticClass() : AProjetoGameplayGameMode::StaticClass();
			if (!GMClass || !GMClass->IsChildOf(ExpectedGMBase))
			{
				UE_LOG(LogTemp, Error, TEXT("ProjetoMigrate: Invalid DefaultGameMode on %s (%s)"),
					*MapPath, GMClass ? *GMClass->GetName() : TEXT("null"));
				return 1;
			}
		}

		MapPkg->MarkPackageDirty();
		if (!UPackage::SavePackage(MapPkg, World, RF_NoFlags, *MapFilename, GError, nullptr, false, true, SAVE_NoError))
		{
			UE_LOG(LogTemp, Error, TEXT("ProjetoMigrate: Failed saving map %s"), *MapPath);
			return 1;
		}
		UE_LOG(LogTemp, Display, TEXT("ProjetoMigrate: Removed %d old actors, respawned %d native-backed actors, and saved map %s"),
			OldBPActors.Num(), RespawnedCount, *MapPath);
	}

	UE_LOG(LogTemp, Display, TEXT("ProjetoMigrate: COMPLETE (11 Blueprints + 4 Maps migrated cleanly)"));
	return 0;
}
