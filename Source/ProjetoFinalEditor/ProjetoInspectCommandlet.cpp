#include "ProjetoInspectCommandlet.h"

#include "AssetRegistryModule.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "EdGraph/EdGraphPin.h"
#include "Engine/Blueprint.h"
#include "Engine/Level.h"
#include "Engine/SCS_Node.h"
#include "Engine/SimpleConstructionScript.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"
#include "WidgetBlueprint.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Widget.h"
#include "Engine/LevelScriptBlueprint.h"

namespace
{
	const FString DefaultOutputJsonPath = TEXT("/Users/leonardonapoles/.gemini/antigravity/brain/9d47c8e3-e744-4768-b930-131d878d4057/scratch/project_inspection.json");

	TSharedPtr<FJsonObject> MakeVecObj(const FVector& V)
	{
		TSharedPtr<FJsonObject> Obj = MakeShared<FJsonObject>();
		Obj->SetNumberField(TEXT("x"), V.X);
		Obj->SetNumberField(TEXT("y"), V.Y);
		Obj->SetNumberField(TEXT("z"), V.Z);
		return Obj;
	}

	TSharedPtr<FJsonObject> MakeRotObj(const FRotator& R)
	{
		TSharedPtr<FJsonObject> Obj = MakeShared<FJsonObject>();
		Obj->SetNumberField(TEXT("pitch"), R.Pitch);
		Obj->SetNumberField(TEXT("yaw"), R.Yaw);
		Obj->SetNumberField(TEXT("roll"), R.Roll);
		return Obj;
	}

	TSharedPtr<FJsonObject> ExportNonDefaultProperties(UObject* Obj, UObject* Defaults)
	{
		TSharedPtr<FJsonObject> PropsObj = MakeShared<FJsonObject>();
		if (!Obj)
		{
			return PropsObj;
		}

		UClass* Cls = Obj->GetClass();
		for (TFieldIterator<FProperty> PropIt(Cls); PropIt; ++PropIt)
		{
			FProperty* Prop = *PropIt;
			if (!Prop || Prop->HasAnyPropertyFlags(CPF_Transient | CPF_DisableEditOnInstance))
			{
				continue;
			}
			// Skip internal ubergraph frame or boilerplate unless defined on BP/native gameplay class
			UClass* OwnerClass = Prop->GetOwnerClass();
			if (OwnerClass == UObject::StaticClass())
			{
				continue;
			}
			const bool bIsComponentOrActorBase =
				(OwnerClass == AActor::StaticClass() || OwnerClass == UActorComponent::StaticClass() || OwnerClass == USceneComponent::StaticClass());
			if (bIsComponentOrActorBase)
			{
				// Still capture key transform/tick/lifespan/collision/visibility props when differing
				const FString PName = Prop->GetName();
				if (PName != TEXT("RelativeLocation") && PName != TEXT("RelativeRotation") && PName != TEXT("RelativeScale3D") &&
					PName != TEXT("InitialLifeSpan") && PName != TEXT("Tags") && PName != TEXT("bGenerateOverlapEvents") &&
					PName != TEXT("CollisionProfileName") && PName != TEXT("Mobility"))
				{
					continue;
				}
			}

			if (Defaults && Defaults->GetClass()->IsChildOf(OwnerClass))
			{
				const void* ValPtr = Prop->ContainerPtrToValuePtr<void>(Obj);
				const void* DefPtr = Prop->ContainerPtrToValuePtr<void>(Defaults);
				if (Prop->Identical(ValPtr, DefPtr))
				{
					continue;
				}
			}

			FString ExportedText;
			const void* ValPtr = Prop->ContainerPtrToValuePtr<void>(Obj);
			const void* DefPtr = (Defaults && Defaults->GetClass()->IsChildOf(OwnerClass)) ? Prop->ContainerPtrToValuePtr<void>(Defaults) : nullptr;
			Prop->ExportText_Direct(ExportedText, ValPtr, DefPtr, Obj, PPF_None);
			PropsObj->SetStringField(Prop->GetName(), ExportedText);
		}
		return PropsObj;
	}

	TSharedPtr<FJsonObject> ExportAllOwnerProperties(UObject* Obj, UClass* StopAtClass)
	{
		TSharedPtr<FJsonObject> PropsObj = MakeShared<FJsonObject>();
		if (!Obj)
		{
			return PropsObj;
		}
		for (TFieldIterator<FProperty> PropIt(Obj->GetClass()); PropIt; ++PropIt)
		{
			FProperty* Prop = *PropIt;
			if (!Prop || Prop->HasAnyPropertyFlags(CPF_Transient))
			{
				continue;
			}
			UClass* OwnerClass = Prop->GetOwnerClass();
			if (StopAtClass && OwnerClass != StopAtClass && !OwnerClass->IsChildOf(StopAtClass))
			{
				continue;
			}
			FString ExportedText;
			const void* ValPtr = Prop->ContainerPtrToValuePtr<void>(Obj);
			Prop->ExportText_Direct(ExportedText, ValPtr, nullptr, Obj, PPF_None);
			PropsObj->SetStringField(Prop->GetName(), ExportedText);
		}
		return PropsObj;
	}

	TArray<TSharedPtr<FJsonValue>> DumpGraphList(const TArray<UEdGraph*>& Graphs)
	{
		TArray<TSharedPtr<FJsonValue>> OutGraphs;
		for (UEdGraph* Graph : Graphs)
		{
			if (!Graph) continue;
			TSharedPtr<FJsonObject> GObj = MakeShared<FJsonObject>();
			GObj->SetStringField(TEXT("name"), Graph->GetName());

			TArray<TSharedPtr<FJsonValue>> NodesArr;
			for (UEdGraphNode* Node : Graph->Nodes)
			{
				if (!Node) continue;
				TSharedPtr<FJsonObject> NObj = MakeShared<FJsonObject>();
				NObj->SetStringField(TEXT("class"), Node->GetClass()->GetName());
				NObj->SetStringField(TEXT("title"), Node->GetNodeTitle(ENodeTitleType::FullTitle).ToString());
				NObj->SetStringField(TEXT("pos"), FString::Printf(TEXT("%d,%d"), Node->NodePosX, Node->NodePosY));

				TArray<TSharedPtr<FJsonValue>> PinsArr;
				for (UEdGraphPin* Pin : Node->Pins)
				{
					if (!Pin) continue;
					TSharedPtr<FJsonObject> PObj = MakeShared<FJsonObject>();
					PObj->SetStringField(TEXT("name"), Pin->PinName.ToString());
					PObj->SetStringField(TEXT("dir"), Pin->Direction == EGPD_Input ? TEXT("in") : TEXT("out"));
					PObj->SetStringField(TEXT("type"), Pin->PinType.PinCategory.ToString());
					if (!Pin->DefaultValue.IsEmpty())
					{
						PObj->SetStringField(TEXT("default"), Pin->DefaultValue);
					}
					if (Pin->DefaultObject)
					{
						PObj->SetStringField(TEXT("defaultObject"), Pin->DefaultObject->GetPathName());
					}
					if (!Pin->DefaultTextValue.IsEmpty())
					{
						PObj->SetStringField(TEXT("defaultText"), Pin->DefaultTextValue.ToString());
					}
					if (Pin->LinkedTo.Num() > 0)
					{
						TArray<TSharedPtr<FJsonValue>> Links;
						for (UEdGraphPin* Linked : Pin->LinkedTo)
						{
							if (Linked && Linked->GetOwningNode())
							{
								Links.Add(MakeShared<FJsonValueString>(
									FString::Printf(TEXT("%s.%s"), *Linked->GetOwningNode()->GetNodeTitle(ENodeTitleType::ListView).ToString(), *Linked->PinName.ToString())));
							}
						}
						PObj->SetArrayField(TEXT("links"), Links);
					}
					PinsArr.Add(MakeShared<FJsonValueObject>(PObj));
				}
				NObj->SetArrayField(TEXT("pins"), PinsArr);
				NodesArr.Add(MakeShared<FJsonValueObject>(NObj));
			}
			GObj->SetArrayField(TEXT("nodes"), NodesArr);
			OutGraphs.Add(MakeShared<FJsonValueObject>(GObj));
		}
		return OutGraphs;
	}

	TSharedPtr<FJsonObject> InspectBlueprint(UBlueprint* BP)
	{
		TSharedPtr<FJsonObject> BPObj = MakeShared<FJsonObject>();
		BPObj->SetStringField(TEXT("name"), BP->GetName());
		BPObj->SetStringField(TEXT("path"), BP->GetPathName());
		BPObj->SetStringField(TEXT("class"), BP->GetClass()->GetName());
		BPObj->SetStringField(TEXT("parentClass"), BP->ParentClass ? BP->ParentClass->GetPathName() : TEXT("None"));

		// Blueprint Variables
		TArray<TSharedPtr<FJsonValue>> VarsArr;
		for (const FBPVariableDescription& Var : BP->NewVariables)
		{
			TSharedPtr<FJsonObject> VObj = MakeShared<FJsonObject>();
			VObj->SetStringField(TEXT("name"), Var.VarName.ToString());
			VObj->SetStringField(TEXT("friendlyName"), Var.FriendlyName);
			VObj->SetStringField(TEXT("type"), Var.VarType.PinCategory.ToString());
			if (Var.VarType.PinSubCategoryObject.IsValid())
			{
				VObj->SetStringField(TEXT("subType"), Var.VarType.PinSubCategoryObject->GetPathName());
			}
			VObj->SetStringField(TEXT("defaultValue"), Var.DefaultValue);
			VObj->SetBoolField(TEXT("instanceEditable"), (Var.PropertyFlags & CPF_DisableEditOnInstance) == 0);
			VarsArr.Add(MakeShared<FJsonValueObject>(VObj));
		}
		BPObj->SetArrayField(TEXT("variables"), VarsArr);

		// CDO properties
		if (BP->GeneratedClass)
		{
			UObject* CDO = BP->GeneratedClass->GetDefaultObject(false);
			if (CDO)
			{
				UObject* ParentCDO = BP->ParentClass ? BP->ParentClass->GetDefaultObject(false) : nullptr;
				BPObj->SetObjectField(TEXT("cdoNonDefault"), ExportNonDefaultProperties(CDO, ParentCDO));
				BPObj->SetObjectField(TEXT("cdoOwnProps"), ExportAllOwnerProperties(CDO, BP->GeneratedClass));
			}
		}

		// SimpleConstructionScript components
		TArray<TSharedPtr<FJsonValue>> CompArr;
		if (BP->SimpleConstructionScript)
		{
			for (USCS_Node* Node : BP->SimpleConstructionScript->GetAllNodes())
			{
				if (!Node) continue;
				TSharedPtr<FJsonObject> CObj = MakeShared<FJsonObject>();
				CObj->SetStringField(TEXT("varName"), Node->GetVariableName().ToString());
				CObj->SetStringField(TEXT("componentClass"), Node->ComponentClass ? Node->ComponentClass->GetPathName() : TEXT("None"));
				CObj->SetStringField(TEXT("parentVariable"), Node->ParentComponentOrVariableName.ToString());
				CObj->SetBoolField(TEXT("isRoot"), Node == BP->SimpleConstructionScript->GetDefaultSceneRootNode() || BP->SimpleConstructionScript->GetRootNodes().Contains(Node));
				if (Node->ComponentTemplate)
				{
					UObject* TemplateDef = Node->ComponentTemplate->GetClass()->GetDefaultObject();
					CObj->SetObjectField(TEXT("properties"), ExportNonDefaultProperties(Node->ComponentTemplate, TemplateDef));
				}
				CompArr.Add(MakeShared<FJsonValueObject>(CObj));
			}
		}
		BPObj->SetArrayField(TEXT("scsComponents"), CompArr);

		// Native / Inherited Component templates on CDO
		if (BP->GeneratedClass)
		{
			if (AActor* ActorCDO = Cast<AActor>(BP->GeneratedClass->GetDefaultObject(false)))
			{
				TArray<TSharedPtr<FJsonValue>> NativeCompsArr;
				TInlineComponentArray<UActorComponent*> Comps;
				ActorCDO->GetComponents(Comps);
				UObject* ParentCDO = BP->ParentClass ? BP->ParentClass->GetDefaultObject(false) : nullptr;
				for (UActorComponent* Comp : Comps)
				{
					if (!Comp) continue;
					TSharedPtr<FJsonObject> NCObj = MakeShared<FJsonObject>();
					NCObj->SetStringField(TEXT("name"), Comp->GetName());
					NCObj->SetStringField(TEXT("class"), Comp->GetClass()->GetPathName());
					UObject* DefComp = Comp->GetClass()->GetDefaultObject();
					if (AActor* ParentActorCDO = Cast<AActor>(ParentCDO))
					{
						if (UObject* Found = ParentActorCDO->GetDefaultSubobjectByName(Comp->GetFName()))
						{
							DefComp = Found;
						}
					}
					NCObj->SetObjectField(TEXT("properties"), ExportNonDefaultProperties(Comp, DefComp));
					NativeCompsArr.Add(MakeShared<FJsonValueObject>(NCObj));
				}
				BPObj->SetArrayField(TEXT("inheritedComponents"), NativeCompsArr);
			}
		}

		// Graphs
		BPObj->SetArrayField(TEXT("ubergraphPages"), DumpGraphList(BP->UbergraphPages));
		BPObj->SetArrayField(TEXT("functionGraphs"), DumpGraphList(BP->FunctionGraphs));

		// WidgetTree if WidgetBlueprint
		if (UWidgetBlueprint* WBP = Cast<UWidgetBlueprint>(BP))
		{
			if (WBP->WidgetTree)
			{
				TArray<TSharedPtr<FJsonValue>> WidgetsArr;
				TArray<UWidget*> AllWidgets;
				WBP->WidgetTree->GetAllWidgets(AllWidgets);
				for (UWidget* W : AllWidgets)
				{
					if (!W) continue;
					TSharedPtr<FJsonObject> WObj = MakeShared<FJsonObject>();
					WObj->SetStringField(TEXT("name"), W->GetName());
					WObj->SetStringField(TEXT("class"), W->GetClass()->GetName());
					WObj->SetObjectField(TEXT("properties"), ExportNonDefaultProperties(W, W->GetClass()->GetDefaultObject()));
					WidgetsArr.Add(MakeShared<FJsonValueObject>(WObj));
				}
				BPObj->SetArrayField(TEXT("widgets"), WidgetsArr);
			}
		}

		return BPObj;
	}
}

UProjetoInspectCommandlet::UProjetoInspectCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
}

int32 UProjetoInspectCommandlet::Main(const FString& Params)
{
	FString OutputJsonPath = DefaultOutputJsonPath;
	FString ParsedOutPath;
	if (FParse::Value(*Params, TEXT("OutPath="), ParsedOutPath) && !ParsedOutPath.IsEmpty())
	{
		OutputJsonPath = ParsedOutPath;
	}

	TSharedPtr<FJsonObject> RootObj = MakeShared<FJsonObject>();

	// 1. Inspect Blueprints in /Game/blueprints and /Game/UI
	TArray<TSharedPtr<FJsonValue>> BlueprintsArr;
	TArray<FString> AssetDirs = { TEXT("/Game/blueprints"), TEXT("/Game/UI") };
	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
	IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();

	TArray<FAssetData> Assets;
	for (const FString& Dir : AssetDirs)
	{
		AssetRegistry.GetAssetsByPath(*Dir, Assets, true);
	}

	for (const FAssetData& Data : Assets)
	{
		UObject* Loaded = Data.GetAsset();
		if (UBlueprint* BP = Cast<UBlueprint>(Loaded))
		{
			BlueprintsArr.Add(MakeShared<FJsonValueObject>(InspectBlueprint(BP)));
		}
	}
	RootObj->SetArrayField(TEXT("blueprints"), BlueprintsArr);

	// 2. Inspect Levels
	TArray<FString> MapPaths = {
		TEXT("/Game/LEVELS/0-menu"),
		TEXT("/Game/LEVELS/1-villa"),
		TEXT("/Game/LEVELS/2-burgo"),
		TEXT("/Game/LEVELS/3-castelo")
	};

	TArray<TSharedPtr<FJsonValue>> MapsArr;
	for (const FString& MapPkgPath : MapPaths)
	{
		FString Filename;
		if (!FPackageName::DoesPackageExist(MapPkgPath, nullptr, &Filename))
		{
			UE_LOG(LogTemp, Error, TEXT("Map missing: %s"), *MapPkgPath);
			continue;
		}
		UPackage* MapPkg = LoadPackage(nullptr, *MapPkgPath, LOAD_None);
		UWorld* World = MapPkg ? UWorld::FindWorldInPackage(MapPkg) : nullptr;
		if (!World)
		{
			UE_LOG(LogTemp, Error, TEXT("Could not load UWorld in %s"), *MapPkgPath);
			continue;
		}

		TSharedPtr<FJsonObject> MapObj = MakeShared<FJsonObject>();
		MapObj->SetStringField(TEXT("mapPath"), MapPkgPath);

		if (AWorldSettings* WS = World->GetWorldSettings())
		{
			MapObj->SetStringField(TEXT("gameModeOverride"), WS->DefaultGameMode ? WS->DefaultGameMode->GetPathName() : TEXT("None"));
		}

		if (ULevel* Level = World->PersistentLevel)
		{
			if (ULevelScriptBlueprint* LSB = Level->GetLevelScriptBlueprint(true))
			{
				MapObj->SetArrayField(TEXT("levelBlueprintGraphs"), DumpGraphList(LSB->UbergraphPages));
			}

			TArray<TSharedPtr<FJsonValue>> ActorsArr;
			int32 NonZeroTransformCount = 0;
			for (AActor* Actor : Level->Actors)
			{
				if (!Actor) continue;
				UClass* ActorClass = Actor->GetClass();
				const FString ClassPath = ActorClass->GetPathName();
				if (!ClassPath.Contains(TEXT("/Game/blueprints/")) && !ClassPath.Contains(TEXT("/Game/Audio/")))
				{
					continue;
				}
				TSharedPtr<FJsonObject> AObj = MakeShared<FJsonObject>();
				AObj->SetStringField(TEXT("name"), Actor->GetName());
				AObj->SetStringField(TEXT("label"), Actor->GetActorLabel());
				AObj->SetStringField(TEXT("classPath"), ClassPath);
				AObj->SetStringField(TEXT("folderPath"), Actor->GetFolderPath().ToString());

				TArray<TSharedPtr<FJsonValue>> TagsArr;
				for (const FName& Tag : Actor->Tags)
				{
					TagsArr.Add(MakeShared<FJsonValueString>(Tag.ToString()));
				}
				AObj->SetArrayField(TEXT("tags"), TagsArr);

				const FTransform T = Actor->GetActorTransform();
				AObj->SetStringField(TEXT("transform"), T.ToString());

				if (USceneComponent* RootComp = Actor->GetRootComponent())
				{
					const FVector Loc = RootComp->GetRelativeLocation();
					const FRotator Rot = RootComp->GetRelativeRotation();
					const FVector Scale = RootComp->GetRelativeScale3D();
					if (!Loc.IsNearlyZero(KINDA_SMALL_NUMBER))
					{
						++NonZeroTransformCount;
					}
					AObj->SetObjectField(TEXT("rootLocation"), MakeVecObj(Loc));
					AObj->SetObjectField(TEXT("rootRotation"), MakeRotObj(Rot));
					AObj->SetObjectField(TEXT("rootScale"), MakeVecObj(Scale));
				}

				// Component overrides (other than RootComponent)
				TArray<TSharedPtr<FJsonValue>> CompOverridesArr;
				TInlineComponentArray<USceneComponent*> SceneComps;
				Actor->GetComponents(SceneComps);
				for (USceneComponent* Comp : SceneComps)
				{
					if (!Comp || Comp == Actor->GetRootComponent())
					{
						continue;
					}
					const USceneComponent* Arch = Cast<USceneComponent>(Comp->GetArchetype());
					bool bHasOverride = false;
					TSharedPtr<FJsonObject> CObj = MakeShared<FJsonObject>();
					CObj->SetStringField(TEXT("name"), Comp->GetName());

					if (Arch)
					{
						if (!Comp->GetRelativeLocation().Equals(Arch->GetRelativeLocation(), KINDA_SMALL_NUMBER))
						{
							CObj->SetObjectField(TEXT("loc"), MakeVecObj(Comp->GetRelativeLocation()));
							bHasOverride = true;
						}
						if (!Comp->GetRelativeRotation().Equals(Arch->GetRelativeRotation(), KINDA_SMALL_NUMBER))
						{
							CObj->SetObjectField(TEXT("rot"), MakeRotObj(Comp->GetRelativeRotation()));
							bHasOverride = true;
						}
						if (!Comp->GetRelativeScale3D().Equals(Arch->GetRelativeScale3D(), KINDA_SMALL_NUMBER))
						{
							CObj->SetObjectField(TEXT("scale"), MakeVecObj(Comp->GetRelativeScale3D()));
							bHasOverride = true;
						}
					}

					if (const UBoxComponent* BoxComp = Cast<UBoxComponent>(Comp))
					{
						const UBoxComponent* BoxArch = Cast<UBoxComponent>(Comp->GetArchetype());
						if (BoxArch && !BoxComp->GetUnscaledBoxExtent().Equals(BoxArch->GetUnscaledBoxExtent(), KINDA_SMALL_NUMBER))
						{
							CObj->SetObjectField(TEXT("boxExtent"), MakeVecObj(BoxComp->GetUnscaledBoxExtent()));
							bHasOverride = true;
						}
					}
					if (const USphereComponent* SphereComp = Cast<USphereComponent>(Comp))
					{
						const USphereComponent* SphereArch = Cast<USphereComponent>(Comp->GetArchetype());
						if (SphereArch && !FMath::IsNearlyEqual(SphereComp->GetUnscaledSphereRadius(), SphereArch->GetUnscaledSphereRadius(), KINDA_SMALL_NUMBER))
						{
							CObj->SetNumberField(TEXT("sphereRadius"), SphereComp->GetUnscaledSphereRadius());
							bHasOverride = true;
						}
					}

					if (bHasOverride)
					{
						CompOverridesArr.Add(MakeShared<FJsonValueObject>(CObj));
					}
				}
				AObj->SetArrayField(TEXT("componentOverrides"), CompOverridesArr);

				UObject* CDO = ActorClass->GetDefaultObject(false);
				AObj->SetObjectField(TEXT("instanceNonDefault"), ExportNonDefaultProperties(Actor, CDO));
				AObj->SetObjectField(TEXT("ownClassProps"), ExportAllOwnerProperties(Actor, ActorClass));
				ActorsArr.Add(MakeShared<FJsonValueObject>(AObj));
			}
			UE_LOG(LogTemp, Display, TEXT("ProjetoInspect: Map %s -> %d matching actors (%d with non-zero rootLocation)"),
				*MapPkgPath, ActorsArr.Num(), NonZeroTransformCount);
			MapObj->SetArrayField(TEXT("actors"), ActorsArr);
		}
		MapsArr.Add(MakeShared<FJsonValueObject>(MapObj));
	}
	RootObj->SetArrayField(TEXT("maps"), MapsArr);

	FString JsonStr;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&JsonStr);
	FJsonSerializer::Serialize(RootObj.ToSharedRef(), Writer);

	if (!FFileHelper::SaveStringToFile(JsonStr, *OutputJsonPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		UE_LOG(LogTemp, Error, TEXT("Failed writing %s"), *OutputJsonPath);
		return 1;
	}

	UE_LOG(LogTemp, Display, TEXT("ProjetoInspect wrote %s (%d bytes)"), *OutputJsonPath, JsonStr.Len());
	return 0;
}
