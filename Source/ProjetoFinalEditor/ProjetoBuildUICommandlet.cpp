#include "ProjetoBuildUICommandlet.h"

#include "Actors/GateActor.h"
#include "Animation/MovieScene2DTransformSection.h"
#include "Animation/MovieScene2DTransformTrack.h"
#include "Animation/WidgetAnimation.h"
#include "Blueprint/WidgetTree.h"
#include "Channels/MovieSceneChannelProxy.h"
#include "Channels/MovieSceneFloatChannel.h"
#include "Components/ActorComponent.h"
#include "Components/BackgroundBlur.h"
#include "Components/Border.h"
#include "Components/BorderSlot.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/SafeZone.h"
#include "Components/SceneComponent.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "Engine/Texture2D.h"
#include "Factories/TextureFactory.h"
#include "Fonts/CompositeFont.h"
#include "Game/ProjetoMainMenuGameMode.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "MovieScene.h"
#include "Player/RatinhoCharacter.h"
#include "Sections/MovieSceneFloatSection.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "Tracks/MovieSceneFloatTrack.h"
#include "UI/ProjetoGameOverWidget.h"
#include "UI/ProjetoHUDWidget.h"
#include "UI/ProjetoMenuButton.h"
#include "UI/ProjetoMainMenuWidget.h"
#include "UI/ProjetoPauseMenuWidget.h"
#include "UI/ProjetoVictoryWidget.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"
#include "WidgetBlueprint.h"

namespace
{
	const FString PngDir = TEXT("/Users/leonardonapoles/.gemini/antigravity/brain/9d47c8e3-e744-4768-b930-131d878d4057/scratch/ui_pngs_v3");
	const FString FontDir = TEXT("/Users/leonardonapoles/.gemini/antigravity/brain/9d47c8e3-e744-4768-b930-131d878d4057/scratch/fonts");

	// Pixel-Gothic Dreamcore Palette
	const FLinearColor ColIvory(0.97f, 0.95f, 0.90f, 1.0f);
	const FLinearColor ColLavender(0.76f, 0.71f, 0.96f, 1.0f);
	const FLinearColor ColGold(0.96f, 0.80f, 0.36f, 1.0f);
	const FLinearColor ColCrimson(0.92f, 0.30f, 0.34f, 1.0f);
	const FLinearColor ColInkDark(0.08f, 0.05f, 0.14f, 1.0f);
	const FLinearColor ColShadow(0.02f, 0.015f, 0.04f, 0.92f);

	struct FTexCache
	{
		UTexture2D* ScrimLeft = nullptr;
		UTexture2D* VigRadial = nullptr;
		UTexture2D* HudPill = nullptr;
		UTexture2D* HudPillGold = nullptr;
		UTexture2D* MenuPanel = nullptr;
		UTexture2D* DividerDream = nullptr;
		UTexture2D* TitleCrest = nullptr;
		UTexture2D* BtnNorm = nullptr;
		UTexture2D* BtnHov = nullptr;
		UTexture2D* BtnPrs = nullptr;
		UTexture2D* BtnPrimNorm = nullptr;
		UTexture2D* BtnPrimHov = nullptr;
		UTexture2D* BtnPrimPrs = nullptr;
		UTexture2D* KeycapClean = nullptr;
		UTexture2D* HeartFull = nullptr;
		UTexture2D* HeartEmpty = nullptr;
		UTexture2D* IconCoin = nullptr;
		UTexture2D* IconSkull = nullptr;
		UTexture2D* IconGate = nullptr;
		UTexture2D* SpeechBubble = nullptr;
		UTexture2D* SpeechTail = nullptr;
	};

	struct FFontCache
	{
		UFont* Display = nullptr;
		UFont* Body = nullptr;
	};

	bool SavePkg(UObject* Asset)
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

	void PreserveNativeCDOComponents(UBlueprint* BP)
	{
		if (!BP || !BP->GeneratedClass || !BP->ParentClass) return;
		UObject* BPCDO = BP->GeneratedClass->GetDefaultObject(false);
		UObject* ParentCDO = BP->ParentClass->GetDefaultObject(false);
		if (!BPCDO || !ParentCDO) return;

		for (TFieldIterator<FObjectProperty> PropIt(BP->ParentClass); PropIt; ++PropIt)
		{
			FObjectProperty* ObjProp = *PropIt;
			if (!ObjProp || !ObjProp->PropertyClass || !ObjProp->PropertyClass->IsChildOf(UActorComponent::StaticClass()))
			{
				continue;
			}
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
	}

	UTexture2D* ImportUITexture(const FString& AssetName, const FString& PngFilePath, TextureFilter FilterMode)
	{
		TArray<uint8> Bytes;
		if (!FFileHelper::LoadFileToArray(Bytes, *PngFilePath) || Bytes.Num() == 0)
		{
			UE_LOG(LogTemp, Error, TEXT("ProjetoBuildUI: Missing PNG %s"), *PngFilePath);
			return nullptr;
		}

		const FString PkgPath = FString::Printf(TEXT("/Game/UI/Textures/%s"), *AssetName);
		UPackage* Pkg = CreatePackage(*PkgPath);
		Pkg->FullyLoad();

		UTextureFactory* Factory = NewObject<UTextureFactory>();
		Factory->AddToRoot();
		Factory->SuppressImportOverwriteDialog();
		Factory->LODGroup = TEXTUREGROUP_UI;
		Factory->MipGenSettings = TMGS_NoMipmaps;
		Factory->CompressionSettings = TC_EditorIcon;

		const uint8* Ptr = Bytes.GetData();
		UObject* Imported = Factory->FactoryCreateBinary(
			UTexture2D::StaticClass(),
			Pkg,
			*AssetName,
			RF_Public | RF_Standalone,
			nullptr,
			TEXT("png"),
			Ptr,
			Ptr + Bytes.Num(),
			GWarn);
		Factory->RemoveFromRoot();

		UTexture2D* Tex = Cast<UTexture2D>(Imported);
		if (!Tex)
		{
			UE_LOG(LogTemp, Error, TEXT("ProjetoBuildUI: Texture import failed for %s"), *AssetName);
			return nullptr;
		}

		Tex->LODGroup = TEXTUREGROUP_UI;
		Tex->MipGenSettings = TMGS_NoMipmaps;
		Tex->CompressionSettings = TC_EditorIcon;
		Tex->SRGB = true;
		Tex->Filter = FilterMode;
		Tex->AddressX = TA_Clamp;
		Tex->AddressY = TA_Clamp;
		Tex->UpdateResource();

		if (!SavePkg(Tex))
		{
			UE_LOG(LogTemp, Error, TEXT("ProjetoBuildUI: Failed saving texture %s"), *PkgPath);
			return nullptr;
		}
		return Tex;
	}

	UFont* CreateInlineRuntimeFont(const FString& FontAssetName, const FString& TtfPath, int32 LegacySize)
	{
		TArray<uint8> RawBytes;
		if (!FFileHelper::LoadFileToArray(RawBytes, *TtfPath) || RawBytes.Num() == 0)
		{
			UE_LOG(LogTemp, Error, TEXT("ProjetoBuildUI: Missing TTF %s"), *TtfPath);
			return nullptr;
		}

		const FString FaceAssetName = FontAssetName + TEXT("_Face");
		const FString FacePkgPath = FString::Printf(TEXT("/Game/UI/Fonts/%s"), *FaceAssetName);
		UPackage* FacePkg = CreatePackage(*FacePkgPath);
		FacePkg->FullyLoad();

		UFontFace* Face = NewObject<UFontFace>(FacePkg, *FaceAssetName, RF_Public | RF_Standalone);
		Face->InitializeFromBulkData(TtfPath, EFontHinting::Default, RawBytes.GetData(), RawBytes.Num());
		Face->LoadingPolicy = EFontLoadingPolicy::Inline;
		Face->CacheSubFaces();
		if (!SavePkg(Face))
		{
			UE_LOG(LogTemp, Error, TEXT("ProjetoBuildUI: Failed saving FontFace %s"), *FacePkgPath);
			return nullptr;
		}

		const FString FontPkgPath = FString::Printf(TEXT("/Game/UI/Fonts/%s"), *FontAssetName);
		UPackage* FontPkg = CreatePackage(*FontPkgPath);
		FontPkg->FullyLoad();

		UFont* Font = NewObject<UFont>(FontPkg, *FontAssetName, RF_Public | RF_Standalone);
		Font->FontCacheType = EFontCacheType::Runtime;
		Font->LegacyFontSize = LegacySize;
		Font->CompositeFont.DefaultTypeface.Fonts.Reset();
		FTypefaceEntry Entry(FName(TEXT("Regular")));
		Entry.Font = FFontData(Face);
		Font->CompositeFont.DefaultTypeface.Fonts.Add(Entry);

		if (!SavePkg(Font))
		{
			UE_LOG(LogTemp, Error, TEXT("ProjetoBuildUI: Failed saving Font %s"), *FontPkgPath);
			return nullptr;
		}
		return Font;
	}

	FSlateBrush MakeBoxBrush(UTexture2D* Tex, float MarginPx, const FLinearColor& Tint = FLinearColor::White)
	{
		FSlateBrush Brush;
		Brush.SetResourceObject(Tex);
		Brush.ImageSize = Tex ? FVector2D(Tex->GetSizeX(), Tex->GetSizeY()) : FVector2D(32.0f, 32.0f);
		Brush.DrawAs = ESlateBrushDrawType::Box;
		const float U = Tex ? (MarginPx / FMath::Max(1.0f, static_cast<float>(Tex->GetSizeX()))) : 0.25f;
		const float V = Tex ? (MarginPx / FMath::Max(1.0f, static_cast<float>(Tex->GetSizeY()))) : 0.25f;
		Brush.Margin = FMargin(U, V, U, V);
		Brush.TintColor = FSlateColor(Tint);
		return Brush;
	}

	FSlateBrush MakeImageBrush(UTexture2D* Tex, const FVector2D& Size, const FLinearColor& Tint = FLinearColor::White)
	{
		FSlateBrush Brush;
		Brush.SetResourceObject(Tex);
		Brush.ImageSize = Size;
		Brush.DrawAs = ESlateBrushDrawType::Image;
		Brush.TintColor = FSlateColor(Tint);
		return Brush;
	}

	FSlateBrush MakeNoDrawBrush()
	{
		FSlateBrush Brush;
		Brush.DrawAs = ESlateBrushDrawType::NoDrawType;
		return Brush;
	}

	FSlateFontInfo MakeFontInfo(UFont* Font, int32 Size, int32 LetterSpacing = 0, float OutlineSize = 1.0f, const FLinearColor& OutlineCol = ColShadow)
	{
		FSlateFontInfo Info(Font, Size);
		Info.TypefaceFontName = FName(TEXT("Regular"));
		Info.LetterSpacing = LetterSpacing;
		Info.OutlineSettings.OutlineSize = OutlineSize;
		Info.OutlineSettings.OutlineColor = OutlineCol;
		return Info;
	}

	UTextBlock* MakeText(UWidgetTree* Tree, const FName& Name, const FString& Text, UFont* Font, int32 Size,
		const FLinearColor& Color, ETextJustify::Type Justify = ETextJustify::Left, int32 LetterSpacing = 0, float OutlineSize = 1.0f)
	{
		UTextBlock* TB = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
		TB->SetText(FText::FromString(Text));
		TB->SetFont(MakeFontInfo(Font, Size, LetterSpacing, OutlineSize, ColShadow));
		TB->SetColorAndOpacity(FSlateColor(Color));
		TB->SetShadowOffset(FVector2D(1.5f, 1.5f));
		TB->SetShadowColorAndOpacity(ColShadow);
		TB->SetJustification(Justify);
		return TB;
	}

	UButton* MakeEditorialButton(UWidgetTree* Tree, const FName& BtnName, const FString& LabelText, const FTexCache& Tex,
		UFont* Font, bool bLeftAligned, bool bPrimaryPill, int32 FontSize = 19)
	{
		UButton* Btn = Tree->ConstructWidget<UProjetoMenuButton>(UProjetoMenuButton::StaticClass(), BtnName);
		Btn->IsFocusable = true;

		FButtonStyle Style;
		if (bPrimaryPill)
		{
			Style.SetNormal(MakeImageBrush(Tex.BtnPrimNorm, FVector2D(290.0f, 54.0f)));
			Style.SetHovered(MakeImageBrush(Tex.BtnPrimHov, FVector2D(290.0f, 54.0f)));
			Style.SetPressed(MakeImageBrush(Tex.BtnPrimPrs, FVector2D(290.0f, 54.0f)));
			Style.SetNormalPadding(FMargin(20.0f, 8.0f));
			Style.SetPressedPadding(FMargin(20.0f, 10.0f, 20.0f, 6.0f));
		}
		else
		{
			Style.SetNormal(MakeImageBrush(Tex.BtnNorm, FVector2D(290.0f, 48.0f)));
			Style.SetHovered(MakeImageBrush(Tex.BtnHov, FVector2D(290.0f, 48.0f)));
			Style.SetPressed(MakeImageBrush(Tex.BtnPrs, FVector2D(290.0f, 48.0f)));
			Style.SetNormalPadding(FMargin(18.0f, 8.0f));
			Style.SetPressedPadding(FMargin(18.0f, 10.0f, 18.0f, 6.0f));
		}
		Btn->SetStyle(Style);

		const FName LabelName(*FString::Printf(TEXT("%s_Label"), *BtnName.ToString()));
		UTextBlock* Label = MakeText(
			Tree,
			LabelName,
			LabelText,
			Font,
			FontSize,
			bPrimaryPill ? ColGold : ColIvory,
			bLeftAligned ? ETextJustify::Left : ETextJustify::Center,
			140,
			1.5f);
		if (UButtonSlot* Slot = Cast<UButtonSlot>(Btn->AddChild(Label)))
		{
			Slot->SetHorizontalAlignment(bLeftAligned ? HAlign_Left : HAlign_Center);
			Slot->SetVerticalAlignment(VAlign_Center);
			Slot->SetPadding(FMargin(bLeftAligned ? 12.0f : 12.0f, 2.0f));
		}
		return Btn;
	}

	UWidget* MakeKeycapRow(UWidgetTree* Tree, const FString& Suffix, const FString& KeyText, const FString& ActionText,
		const FTexCache& Tex, const FFontCache& Fonts)
	{
		UHorizontalBox* Row = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), *FString::Printf(TEXT("KeyRow_%s"), *Suffix));

		UBorder* KeyBorder = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), *FString::Printf(TEXT("KeyCap_%s"), *Suffix));
		KeyBorder->SetBrush(MakeBoxBrush(Tex.KeycapClean, 6.0f));
		KeyBorder->SetPadding(FMargin(12.0f, 5.0f));

		UTextBlock* KeyLabel = MakeText(Tree, *FString::Printf(TEXT("KeyTxt_%s"), *Suffix), KeyText, Fonts.Body, 13, ColGold, ETextJustify::Center);
		if (UBorderSlot* BSlot = Cast<UBorderSlot>(KeyBorder->AddChild(KeyLabel)))
		{
			BSlot->SetHorizontalAlignment(HAlign_Center);
			BSlot->SetVerticalAlignment(VAlign_Center);
		}

		USizeBox* KeyBox = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), *FString::Printf(TEXT("KeySize_%s"), *Suffix));
		KeyBox->SetMinDesiredWidth(190.0f);
		KeyBox->AddChild(KeyBorder);

		UHorizontalBoxSlot* S1 = Row->AddChildToHorizontalBox(KeyBox);
		S1->SetVerticalAlignment(VAlign_Center);
		S1->SetPadding(FMargin(0.0f, 0.0f, 18.0f, 0.0f));

		UTextBlock* Desc = MakeText(Tree, *FString::Printf(TEXT("KeyDesc_%s"), *Suffix), ActionText, Fonts.Body, 17, ColIvory, ETextJustify::Left);
		Row->AddChildToHorizontalBox(Desc)->SetVerticalAlignment(VAlign_Center);

		return Row;
	}

	UWidgetAnimation* AddOpacityAnim(UWidgetBlueprint* WBP, const FName& AnimName, UWidget* TargetWidget, float StartAlpha, float EndAlpha, float DurationSec)
	{
		if (!WBP || !TargetWidget) return nullptr;
		UWidgetAnimation* Anim = NewObject<UWidgetAnimation>(WBP, AnimName, RF_Transactional);
		Anim->SetFlags(RF_Public);

		UMovieScene* Scene = NewObject<UMovieScene>(Anim, NAME_None, RF_Transactional);
		Anim->MovieScene = Scene;
		Scene->SetDisplayRate(FFrameRate(60, 1));
		const FFrameNumber EndFrame = Scene->GetTickResolution().AsFrameNumber(DurationSec);
		Scene->SetPlaybackRange(0, EndFrame.Value);

		const FGuid Guid = Scene->AddPossessable(TargetWidget->GetName(), TargetWidget->GetClass());
		FWidgetAnimationBinding Binding;
		Binding.WidgetName = TargetWidget->GetFName();
		Binding.AnimationGuid = Guid;
		Binding.bIsRootWidget = false;
		Anim->AnimationBindings.Add(Binding);

		UMovieSceneFloatTrack* Track = Scene->AddTrack<UMovieSceneFloatTrack>(Guid);
		Track->SetPropertyNameAndPath(TEXT("RenderOpacity"), TEXT("RenderOpacity"));
		UMovieSceneFloatSection* Section = Cast<UMovieSceneFloatSection>(Track->CreateNewSection());
		Section->SetRange(TRange<FFrameNumber>::All());
		if (FMovieSceneFloatChannel* Channel = Section->GetChannelProxy().GetChannels<FMovieSceneFloatChannel>()[0])
		{
			Channel->AddCubicKey(FFrameNumber(0), StartAlpha);
			Channel->AddCubicKey(EndFrame, EndAlpha);
		}
		Track->AddSection(*Section);

		WBP->Animations.Add(Anim);
		return Anim;
	}

	UWidgetAnimation* AddScalePopAnim(UWidgetBlueprint* WBP, const FName& AnimName, UWidget* TargetWidget, float PeakScale, float DurationSec)
	{
		if (!WBP || !TargetWidget) return nullptr;
		UWidgetAnimation* Anim = NewObject<UWidgetAnimation>(WBP, AnimName, RF_Transactional);
		Anim->SetFlags(RF_Public);

		UMovieScene* Scene = NewObject<UMovieScene>(Anim, NAME_None, RF_Transactional);
		Anim->MovieScene = Scene;
		Scene->SetDisplayRate(FFrameRate(60, 1));
		const FFrameNumber MidFrame = Scene->GetTickResolution().AsFrameNumber(DurationSec * 0.4f);
		const FFrameNumber EndFrame = Scene->GetTickResolution().AsFrameNumber(DurationSec);
		Scene->SetPlaybackRange(0, EndFrame.Value);

		const FGuid Guid = Scene->AddPossessable(TargetWidget->GetName(), TargetWidget->GetClass());
		FWidgetAnimationBinding Binding;
		Binding.WidgetName = TargetWidget->GetFName();
		Binding.AnimationGuid = Guid;
		Binding.bIsRootWidget = false;
		Anim->AnimationBindings.Add(Binding);

		UMovieScene2DTransformTrack* Track = Scene->AddTrack<UMovieScene2DTransformTrack>(Guid);
		Track->SetPropertyNameAndPath(TEXT("RenderTransform"), TEXT("RenderTransform"));
		UMovieScene2DTransformSection* Section = Cast<UMovieScene2DTransformSection>(Track->CreateNewSection());
		Section->SetMask(FMovieScene2DTransformMask(EMovieScene2DTransformChannel::Scale));
		Section->SetRange(TRange<FFrameNumber>::All());

		for (int32 Axis = 0; Axis < 2; ++Axis)
		{
			Section->Scale[Axis].AddCubicKey(FFrameNumber(0), 1.0f);
			Section->Scale[Axis].AddCubicKey(MidFrame, PeakScale);
			Section->Scale[Axis].AddCubicKey(EndFrame, 1.0f);
		}
		Track->AddSection(*Section);

		WBP->Animations.Add(Anim);
		return Anim;
	}

	UWidgetBlueprint* PrepareWidgetBlueprint(const FString& AssetPath, UClass* CppParentClass)
	{
		UWidgetBlueprint* WBP = LoadObject<UWidgetBlueprint>(nullptr, *AssetPath);
		if (!WBP)
		{
			UE_LOG(LogTemp, Error, TEXT("ProjetoBuildUI: Failed loading WBP %s"), *AssetPath);
			return nullptr;
		}

		WBP->Modify();

		for (UEdGraph* Graph : WBP->UbergraphPages)
		{
			if (!Graph) continue;
			TArray<UEdGraphNode*> NodesCopy = Graph->Nodes;
			for (UEdGraphNode* Node : NodesCopy)
			{
				if (Node) Graph->RemoveNode(Node);
			}
		}
		WBP->FunctionGraphs.Empty();
		for (UWidgetAnimation* OldAnim : WBP->Animations)
		{
			if (OldAnim)
			{
				OldAnim->Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors | REN_ForceNoResetLoaders);
			}
		}
		WBP->Animations.Empty();
		WBP->ParentClass = CppParentClass;

		if (WBP->WidgetTree)
		{
			TArray<UWidget*> OldWidgets;
			WBP->WidgetTree->GetAllWidgets(OldWidgets);
			for (UWidget* W : OldWidgets)
			{
				if (W)
				{
					WBP->WidgetTree->RemoveWidget(W);
					W->Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors | REN_ForceNoResetLoaders);
				}
			}
			WBP->WidgetTree->RootWidget = nullptr;
		}

		return WBP;
	}

	UCanvasPanel* BuildSafeCanvasRoot(UWidgetTree* Tree)
	{
		USafeZone* SafeZone = Tree->ConstructWidget<USafeZone>(USafeZone::StaticClass(), TEXT("SafeZone_Root"));
		UCanvasPanel* RootCanvas = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
		SafeZone->AddChild(RootCanvas);
		Tree->RootWidget = SafeZone;
		return RootCanvas;
	}

	bool FinishAndSaveWBP(UWidgetBlueprint* WBP, const FString& Name)
	{
		FBlueprintEditorUtils::RefreshAllNodes(WBP);
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WBP);
		FKismetEditorUtilities::CompileBlueprint(WBP);
		if (WBP->Status == BS_Error)
		{
			UE_LOG(LogTemp, Error, TEXT("ProjetoBuildUI: Compile failed for %s"), *Name);
			return false;
		}
		if (!SavePkg(WBP))
		{
			UE_LOG(LogTemp, Error, TEXT("ProjetoBuildUI: Save failed for %s"), *Name);
			return false;
		}
		UE_LOG(LogTemp, Display, TEXT("ProjetoBuildUI: Built, compiled, and saved %s -> %s"), *Name, *WBP->ParentClass->GetName());
		return true;
	}

	bool BuildMainMenu(const FTexCache& Tex, const FFontCache& Fonts)
	{
		UWidgetBlueprint* WBP = PrepareWidgetBlueprint(TEXT("/Game/UI/WBP_MainMenu.WBP_MainMenu"), UProjetoMainMenuWidget::StaticClass());
		if (!WBP || !WBP->WidgetTree) return false;
		UWidgetTree* Tree = WBP->WidgetTree;

		UCanvasPanel* ScreenCanvas = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("ScreenCanvas"));
		Tree->RootWidget = ScreenCanvas;

		UImage* Scrim = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Img_ScrimLeft"));
		Scrim->SetBrush(MakeImageBrush(Tex.ScrimLeft, FVector2D(512.0f, 32.0f)));
		UCanvasPanelSlot* ScrimSlot = ScreenCanvas->AddChildToCanvas(Scrim);
		ScrimSlot->SetAnchors(FAnchors(0.0f, 0.0f, 0.58f, 1.0f));
		ScrimSlot->SetOffsets(FMargin(0.0f));

		USafeZone* SafeZone = Tree->ConstructWidget<USafeZone>(USafeZone::StaticClass(), TEXT("SafeZone_Root"));
		UCanvasPanelSlot* SafeSlot = ScreenCanvas->AddChildToCanvas(SafeZone);
		SafeSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		SafeSlot->SetOffsets(FMargin(0.0f));

		UCanvasPanel* Root = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
		SafeZone->AddChild(Root);

		// Pixel-Gothic Grimoire Frame on Left over Dreamcore Horizon
		UBorder* CardBorder = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Card_Border"));
		CardBorder->SetBrush(MakeBoxBrush(Tex.MenuPanel, 12.0f));
		CardBorder->SetPadding(FMargin(38.0f, 34.0f, 44.0f, 36.0f));

		UCanvasPanelSlot* MenuAnchor = Root->AddChildToCanvas(CardBorder);
		MenuAnchor->SetAnchors(FAnchors(0.0f, 0.5f, 0.0f, 0.5f));
		MenuAnchor->SetAlignment(FVector2D(0.0f, 0.5f));
		MenuAnchor->SetOffsets(FMargin(74.0f, 0.0f, 0.0f, 0.0f));
		MenuAnchor->SetAutoSize(true);

		UVerticalBox* MenuVBox = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Menu_VBox"));
		CardBorder->AddChild(MenuVBox);

		UImage* Crest = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Img_TitleCrest"));
		Crest->SetBrush(MakeImageBrush(Tex.TitleCrest, FVector2D(96.0f, 48.0f)));
		UVerticalBoxSlot* CrestSlot = MenuVBox->AddChildToVerticalBox(Crest);
		CrestSlot->SetHorizontalAlignment(HAlign_Left);
		CrestSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 10.0f));

		UTextBlock* Eyebrow = MakeText(Tree, TEXT("Txt_Eyebrow"), TEXT("AS AVENTURAS"), Fonts.Body, 14, ColLavender, ETextJustify::Left, 340);
		MenuVBox->AddChildToVerticalBox(Eyebrow)->SetPadding(FMargin(2.0f, 0.0f, 0.0f, 2.0f));

		UTextBlock* Title = MakeText(Tree, TEXT("Txt_Titulo"), TEXT("DO RATINHO"), Fonts.Display, 48, ColIvory, ETextJustify::Left, 60, 2.0f);
		MenuVBox->AddChildToVerticalBox(Title)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 14.0f));

		UImage* Hairline = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Img_Hairline"));
		Hairline->SetBrush(MakeImageBrush(Tex.DividerDream, FVector2D(280.0f, 8.0f)));
		UVerticalBoxSlot* SHair = MenuVBox->AddChildToVerticalBox(Hairline);
		SHair->SetHorizontalAlignment(HAlign_Left);
		SHair->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 26.0f));

		auto AddMenuBtn = [&](const FName& BtnName, const FString& Label, bool bPrimary, float BotPad)
		{
			USizeBox* Box = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), *FString::Printf(TEXT("Box_%s"), *BtnName.ToString()));
			Box->SetWidthOverride(290.0f);
			Box->SetHeightOverride(bPrimary ? 54.0f : 48.0f);
			Box->AddChild(MakeEditorialButton(Tree, BtnName, Label, Tex, Fonts.Body, true, bPrimary, bPrimary ? 20 : 18));
			UVerticalBoxSlot* Sl = MenuVBox->AddChildToVerticalBox(Box);
			Sl->SetHorizontalAlignment(HAlign_Left);
			Sl->SetPadding(FMargin(0.0f, 0.0f, 0.0f, BotPad));
		};

		AddMenuBtn(TEXT("Btn_Jogar"), TEXT("JOGAR"), true, 12.0f);
		AddMenuBtn(TEXT("Btn_Controles"), TEXT("CONTROLES"), false, 10.0f);
		AddMenuBtn(TEXT("Btn_Sair"), TEXT("SAIR"), false, 0.0f);

		// Controls Drawer (toggled by Btn_Controles)
		UBorder* PanelControles = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Panel_Controles"));
		PanelControles->SetBrush(MakeBoxBrush(Tex.MenuPanel, 12.0f));
		PanelControles->SetPadding(FMargin(36.0f, 32.0f));
		PanelControles->SetVisibility(ESlateVisibility::Collapsed);

		UCanvasPanelSlot* CtrlAnchor = Root->AddChildToCanvas(PanelControles);
		CtrlAnchor->SetAnchors(FAnchors(0.0f, 0.5f, 0.0f, 0.5f));
		CtrlAnchor->SetAlignment(FVector2D(0.0f, 0.5f));
		CtrlAnchor->SetOffsets(FMargin(74.0f, 0.0f, 0.0f, 0.0f));
		CtrlAnchor->SetAutoSize(true);

		UVerticalBox* CtrlBox = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Ctrl_VBox"));
		PanelControles->AddChild(CtrlBox);

		UTextBlock* CtrlTitle = MakeText(Tree, TEXT("Txt_CtrlTitulo"), TEXT("CONTROLES"), Fonts.Display, 28, ColGold, ETextJustify::Left, 120);
		CtrlBox->AddChildToVerticalBox(CtrlTitle)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 10.0f));

		UImage* CtrlLine = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Img_CtrlLine"));
		CtrlLine->SetBrush(MakeImageBrush(Tex.DividerDream, FVector2D(440.0f, 8.0f)));
		CtrlBox->AddChildToVerticalBox(CtrlLine)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 18.0f));

		struct FKeyEntry { const TCHAR* Key; const TCHAR* Desc; };
		const FKeyEntry Keys[] = {
			{ TEXT("A/D · DPAD · L-STICK"), TEXT("Mover") },
			{ TEXT("SPACE · A / X / B"), TEXT("Pular e pulo duplo") },
			{ TEXT("SHIFT · LB / L1 / L"), TEXT("Dash") },
			{ TEXT("J/CLIQUE · RB/R1/R"), TEXT("Atacar (gatilho direito também)") },
			{ TEXT("W / ↑ · R-STICK ↑"), TEXT("Mirar para cima") },
			{ TEXT("ESC · START / OPTIONS / +"), TEXT("Pausar") },
		};
		for (int32 i = 0; i < UE_ARRAY_COUNT(Keys); ++i)
		{
			UWidget* Row = MakeKeycapRow(Tree, FString::FromInt(i), Keys[i].Key, Keys[i].Desc, Tex, Fonts);
			CtrlBox->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 11.0f));
		}

		UTextBlock* ControllerTip = MakeText(Tree, TEXT("Txt_ControllerTip"),
			TEXT("Menus: face inferior confirma (Xbox A / PS X / Switch B); face direita volta (Xbox B / PS O / Switch A)."),
			Fonts.Body, 13, ColLavender, ETextJustify::Left, 0);
		ControllerTip->SetAutoWrapText(true);
		USizeBox* ControllerTipWrap = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("Box_ControllerTip"));
		ControllerTipWrap->SetWidthOverride(440.0f);
		ControllerTipWrap->AddChild(ControllerTip);
		CtrlBox->AddChildToVerticalBox(ControllerTipWrap)->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 8.0f));

		UTextBlock* RuleTip = MakeText(Tree, TEXT("Txt_MasteryTip"),
			TEXT("Colete 100% das moedas nas 2 primeiras fases para +1 vida no Castelo."),
			Fonts.Body, 14, ColLavender, ETextJustify::Left, 10);
		RuleTip->SetAutoWrapText(true);
		USizeBox* TipWrap = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("Box_MasteryTip"));
		TipWrap->SetWidthOverride(440.0f);
		TipWrap->AddChild(RuleTip);
		CtrlBox->AddChildToVerticalBox(TipWrap)->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 18.0f));

		USizeBox* BackBox = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("Box_BtnVoltar"));
		BackBox->SetWidthOverride(220.0f);
		BackBox->SetHeightOverride(48.0f);
		BackBox->AddChild(MakeEditorialButton(Tree, TEXT("Btn_Voltar"), TEXT("VOLTAR"), Tex, Fonts.Body, false, true, 17));
		UVerticalBoxSlot* SBack = CtrlBox->AddChildToVerticalBox(BackBox);
		SBack->SetHorizontalAlignment(HAlign_Left);

		AddOpacityAnim(WBP, TEXT("Anim_FadeIn"), CardBorder, 0.0f, 1.0f, 0.30f);
		AddOpacityAnim(WBP, TEXT("Anim_ControlsToggle"), PanelControles, 0.0f, 1.0f, 0.18f);

		return FinishAndSaveWBP(WBP, TEXT("WBP_MainMenu"));
	}

	bool BuildHUD(const FTexCache& Tex, const FFontCache& Fonts)
	{
		UWidgetBlueprint* WBP = PrepareWidgetBlueprint(TEXT("/Game/UI/WBP_HUD.WBP_HUD"), UProjetoHUDWidget::StaticClass());
		if (!WBP || !WBP->WidgetTree) return false;
		UWidgetTree* Tree = WBP->WidgetTree;

		UCanvasPanel* Root = BuildSafeCanvasRoot(Tree);

		// Top-Left Framed Obsidian Pill: Hearts + Objective
		UBorder* StatusPill = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_Status"));
		StatusPill->SetBrush(MakeBoxBrush(Tex.HudPill, 8.0f));
		StatusPill->SetPadding(FMargin(16.0f, 11.0f));
		UCanvasPanelSlot* TLSlot = Root->AddChildToCanvas(StatusPill);
		TLSlot->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 0.0f));
		TLSlot->SetOffsets(FMargin(28.0f, 22.0f, 0.0f, 0.0f));
		TLSlot->SetAutoSize(true);

		UHorizontalBox* StatusRow = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("TopLeft_HBox"));
		StatusPill->AddChild(StatusRow);

		UHorizontalBox* HeartsRow = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Hearts_HBox"));
		UHorizontalBoxSlot* HRSlot = StatusRow->AddChildToHorizontalBox(HeartsRow);
		HRSlot->SetVerticalAlignment(VAlign_Center);
		HRSlot->SetPadding(FMargin(0.0f, 0.0f, 14.0f, 0.0f));

		const TCHAR* HeartNames[3] = { TEXT("Img_Heart1"), TEXT("Img_Heart2"), TEXT("Img_Heart3") };
		for (int32 i = 0; i < 3; ++i)
		{
			UImage* Heart = Tree->ConstructWidget<UImage>(UImage::StaticClass(), HeartNames[i]);
			Heart->SetBrush(MakeImageBrush(Tex.HeartFull, FVector2D(30.0f, 30.0f)));
			if (i >= 1)
			{
				Heart->SetVisibility(ESlateVisibility::Collapsed);
			}
			UHorizontalBoxSlot* HS = HeartsRow->AddChildToHorizontalBox(Heart);
			HS->SetVerticalAlignment(VAlign_Center);
			HS->SetPadding(FMargin(0.0f, 0.0f, i < 2 ? 6.0f : 0.0f, 0.0f));
		}

		UHorizontalBox* ObjRow = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Objective_HBox"));
		StatusRow->AddChildToHorizontalBox(ObjRow)->SetVerticalAlignment(VAlign_Center);

		UImage* ObjIcon = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Img_ObjetivoIcon"));
		ObjIcon->SetBrush(MakeImageBrush(Tex.IconSkull, FVector2D(26.0f, 26.0f)));
		UHorizontalBoxSlot* OS1 = ObjRow->AddChildToHorizontalBox(ObjIcon);
		OS1->SetVerticalAlignment(VAlign_Center);
		OS1->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));

		UTextBlock* TxtObj = MakeText(Tree, TEXT("Txt_Objetivo"), TEXT("0"), Fonts.Body, 20, ColIvory, ETextJustify::Left, 40, 1.5f);
		ObjRow->AddChildToHorizontalBox(TxtObj)->SetVerticalAlignment(VAlign_Center);

		// Top-Right Framed Obsidian Pill: X / Y Coin Counter (turns gold on 100%)
		UBorder* CoinPill = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_Coins"));
		CoinPill->SetBrush(MakeBoxBrush(Tex.HudPill, 8.0f));
		CoinPill->SetPadding(FMargin(16.0f, 11.0f));
		UCanvasPanelSlot* TRSlot = Root->AddChildToCanvas(CoinPill);
		TRSlot->SetAnchors(FAnchors(1.0f, 0.0f, 1.0f, 0.0f));
		TRSlot->SetAlignment(FVector2D(1.0f, 0.0f));
		TRSlot->SetOffsets(FMargin(-28.0f, 22.0f, 0.0f, 0.0f));
		TRSlot->SetAutoSize(true);

		UHorizontalBox* RightHBox = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Coins_HBox"));
		CoinPill->AddChild(RightHBox);

		UImage* ImgMoeda = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Img_Moeda"));
		ImgMoeda->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		ImgMoeda->SetBrush(MakeImageBrush(Tex.IconCoin, FVector2D(28.0f, 28.0f)));
		UHorizontalBoxSlot* RC1 = RightHBox->AddChildToHorizontalBox(ImgMoeda);
		RC1->SetVerticalAlignment(VAlign_Center);
		RC1->SetPadding(FMargin(0.0f, 0.0f, 10.0f, 0.0f));

		UTextBlock* TxtMoedas = MakeText(Tree, TEXT("Txt_Moedas"), TEXT("0 / 0"), Fonts.Body, 21, ColGold, ETextJustify::Right, 30, 1.5f);
		RightHBox->AddChildToHorizontalBox(TxtMoedas)->SetVerticalAlignment(VAlign_Center);

		// Transient Framed Stage Banner (fades out cleanly after 2.4s in C++)
		UBorder* StageBanner = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Box_StageBanner"));
		StageBanner->SetBrush(MakeBoxBrush(Tex.MenuPanel, 12.0f));
		StageBanner->SetPadding(FMargin(36.0f, 16.0f));
		UCanvasPanelSlot* BannerSlot = Root->AddChildToCanvas(StageBanner);
		BannerSlot->SetAnchors(FAnchors(0.5f, 0.12f, 0.5f, 0.12f));
		BannerSlot->SetAlignment(FVector2D(0.5f, 0.0f));
		BannerSlot->SetOffsets(FMargin(0.0f));
		BannerSlot->SetAutoSize(true);

		UVerticalBox* BannerVBox = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("StageBanner_VBox"));
		StageBanner->AddChild(BannerVBox);

		UTextBlock* TxtFase = MakeText(Tree, TEXT("Txt_Fase"), TEXT("A VILA"), Fonts.Display, 28, ColIvory, ETextJustify::Center, 220, 1.5f);
		UVerticalBoxSlot* SBF = BannerVBox->AddChildToVerticalBox(TxtFase);
		SBF->SetHorizontalAlignment(HAlign_Center);
		SBF->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));

		UImage* BannerLine = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Img_BannerLine"));
		BannerLine->SetBrush(MakeImageBrush(Tex.DividerDream, FVector2D(220.0f, 8.0f)));
		BannerVBox->AddChildToVerticalBox(BannerLine)->SetHorizontalAlignment(HAlign_Center);

		// Floating Character Speech Bubble (world-projected in C++ NativeTick)
		UBorder* SpeechBubble = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Panel_SpeechBubble"));
		SpeechBubble->SetBrush(MakeBoxBrush(Tex.SpeechBubble, 10.0f));
		SpeechBubble->SetBrushColor(FLinearColor(0.06f, 0.035f, 0.12f, 1.0f));
		SpeechBubble->SetPadding(FMargin(16.0f, 11.0f));
		SpeechBubble->SetVisibility(ESlateVisibility::Collapsed);
		UCanvasPanelSlot* SBSlot = Root->AddChildToCanvas(SpeechBubble);
		SBSlot->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 0.0f));
		SBSlot->SetAlignment(FVector2D(0.5f, 1.0f));
		SBSlot->SetPosition(FVector2D(400.0f, 240.0f));
		SBSlot->SetAutoSize(true);

		USizeBox* BubbleWidthCap = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("Box_SpeechTextCap"));
		BubbleWidthCap->SetWidthOverride(460.0f);
		SpeechBubble->AddChild(BubbleWidthCap);

		UTextBlock* TxtSpeech = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_SpeechBubble"));
		TxtSpeech->SetText(FText::FromString(TEXT("...")));
		TxtSpeech->SetFont(MakeFontInfo(Fonts.Body, 21, 0, 1.5f, ColInkDark));
		TxtSpeech->SetColorAndOpacity(FSlateColor(ColIvory));
		TxtSpeech->SetShadowColorAndOpacity(FLinearColor(0.015f, 0.01f, 0.035f, 1.0f));
		TxtSpeech->SetShadowOffset(FVector2D(1.5f, 1.5f));
		TxtSpeech->SetJustification(ETextJustify::Center);
		TxtSpeech->SetAutoWrapText(true);
		BubbleWidthCap->AddChild(TxtSpeech);

		UImage* SpeechTail = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Img_SpeechTail"));
		SpeechTail->SetBrush(MakeImageBrush(Tex.SpeechTail, FVector2D(24.0f, 14.0f)));
		SpeechTail->SetVisibility(ESlateVisibility::Collapsed);
		UCanvasPanelSlot* TailSlot = Root->AddChildToCanvas(SpeechTail);
		TailSlot->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 0.0f));
		TailSlot->SetAlignment(FVector2D(0.5f, 0.0f));
		TailSlot->SetPosition(FVector2D(400.0f, 238.0f));
		TailSlot->SetAutoSize(true);

		AddScalePopAnim(WBP, TEXT("Anim_CoinPop"), ImgMoeda, 1.32f, 0.22f);
		AddOpacityAnim(WBP, TEXT("Anim_StageBannerOut"), StageBanner, 1.0f, 0.0f, 0.60f);

		return FinishAndSaveWBP(WBP, TEXT("WBP_HUD"));
	}

	UCanvasPanel* BuildModalBackdrop(UWidgetTree* Tree, const FTexCache& Tex, const FLinearColor& VignetteTint)
	{
		UCanvasPanel* ScreenCanvas = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("ScreenCanvas"));
		Tree->RootWidget = ScreenCanvas;

		UBackgroundBlur* Blur = Tree->ConstructWidget<UBackgroundBlur>(UBackgroundBlur::StaticClass(), TEXT("Blur_Backdrop"));
		Blur->SetBlurStrength(7.0f);
		UCanvasPanelSlot* BS = ScreenCanvas->AddChildToCanvas(Blur);
		BS->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		BS->SetOffsets(FMargin(0.0f));

		UImage* Vig = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Overlay_Fundo"));
		Vig->SetBrush(MakeImageBrush(Tex.VigRadial, FVector2D(256.0f, 256.0f), VignetteTint));
		UCanvasPanelSlot* VS = ScreenCanvas->AddChildToCanvas(Vig);
		VS->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		VS->SetOffsets(FMargin(0.0f));

		USafeZone* SafeZone = Tree->ConstructWidget<USafeZone>(USafeZone::StaticClass(), TEXT("SafeZone_Root"));
		UCanvasPanelSlot* SS = ScreenCanvas->AddChildToCanvas(SafeZone);
		SS->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		SS->SetOffsets(FMargin(0.0f));

		UCanvasPanel* Root = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
		SafeZone->AddChild(Root);
		return Root;
	}

	UVerticalBox* AddFramedCenteredCard(UWidgetTree* Tree, UCanvasPanel* Root, const FTexCache& Tex, UBorder*& OutCard)
	{
		OutCard = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Card_Border"));
		OutCard->SetBrush(MakeBoxBrush(Tex.MenuPanel, 12.0f));
		OutCard->SetPadding(FMargin(48.0f, 38.0f));

		UCanvasPanelSlot* CSlot = Root->AddChildToCanvas(OutCard);
		CSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
		CSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		CSlot->SetOffsets(FMargin(0.0f));
		CSlot->SetAutoSize(true);

		UVerticalBox* VBox = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Content_VBox"));
		OutCard->AddChild(VBox);
		return VBox;
	}

	void AddModalButton(UWidgetTree* Tree, UVerticalBox* Box, const FName& BtnName, const FString& Label,
		const FTexCache& Tex, const FFontCache& Fonts, bool bPrimary, float BotPad)
	{
		USizeBox* SBox = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), *FString::Printf(TEXT("Box_%s"), *BtnName.ToString()));
		SBox->SetWidthOverride(290.0f);
		SBox->SetHeightOverride(bPrimary ? 54.0f : 48.0f);
		SBox->AddChild(MakeEditorialButton(Tree, BtnName, Label, Tex, Fonts.Body, false, bPrimary, bPrimary ? 19 : 18));
		UVerticalBoxSlot* Sl = Box->AddChildToVerticalBox(SBox);
		Sl->SetHorizontalAlignment(HAlign_Center);
		Sl->SetPadding(FMargin(0.0f, 0.0f, 0.0f, BotPad));
	}

	UWidget* MakeIconStatsRow(UWidgetTree* Tree, const FTexCache& Tex, const FFontCache& Fonts, const FString& DefaultEnemies)
	{
		UBorder* StatsFrame = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_StatsRow"));
		StatsFrame->SetBrush(MakeBoxBrush(Tex.HudPill, 8.0f));
		StatsFrame->SetPadding(FMargin(20.0f, 10.0f));

		UHorizontalBox* Row = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Stats_HBox"));
		StatsFrame->AddChild(Row);

		UImage* CoinIcon = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Img_StatCoin"));
		CoinIcon->SetBrush(MakeImageBrush(Tex.IconCoin, FVector2D(26.0f, 26.0f)));
		UHorizontalBoxSlot* S1 = Row->AddChildToHorizontalBox(CoinIcon);
		S1->SetVerticalAlignment(VAlign_Center);
		S1->SetPadding(FMargin(0.0f, 0.0f, 10.0f, 0.0f));

		UTextBlock* CoinsVal = MakeText(Tree, TEXT("Txt_CoinsValue"), TEXT("0"), Fonts.Body, 22, ColGold, ETextJustify::Left, 30, 1.5f);
		UHorizontalBoxSlot* S2 = Row->AddChildToHorizontalBox(CoinsVal);
		S2->SetVerticalAlignment(VAlign_Center);
		S2->SetPadding(FMargin(0.0f, 0.0f, 34.0f, 0.0f));

		UImage* SkullIcon = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Img_StatSkull"));
		SkullIcon->SetBrush(MakeImageBrush(Tex.IconSkull, FVector2D(24.0f, 24.0f)));
		UHorizontalBoxSlot* S3 = Row->AddChildToHorizontalBox(SkullIcon);
		S3->SetVerticalAlignment(VAlign_Center);
		S3->SetPadding(FMargin(0.0f, 0.0f, 10.0f, 0.0f));

		UTextBlock* EnemiesVal = MakeText(Tree, TEXT("Txt_EnemiesValue"), DefaultEnemies, Fonts.Body, 22, ColIvory, ETextJustify::Left, 30, 1.5f);
		Row->AddChildToHorizontalBox(EnemiesVal)->SetVerticalAlignment(VAlign_Center);

		return StatsFrame;
	}

	bool BuildPauseMenu(const FTexCache& Tex, const FFontCache& Fonts)
	{
		UWidgetBlueprint* WBP = PrepareWidgetBlueprint(TEXT("/Game/UI/WBP_PauseMenu.WBP_PauseMenu"), UProjetoPauseMenuWidget::StaticClass());
		if (!WBP || !WBP->WidgetTree) return false;
		UWidgetTree* Tree = WBP->WidgetTree;

		UCanvasPanel* Root = BuildModalBackdrop(Tree, Tex, FLinearColor(1.0f, 1.0f, 1.0f, 0.90f));
		UBorder* Card = nullptr;
		UVerticalBox* Box = AddFramedCenteredCard(Tree, Root, Tex, Card);

		UTextBlock* Title = MakeText(Tree, TEXT("Txt_Titulo"), TEXT("PAUSADO"), Fonts.Display, 38, ColGold, ETextJustify::Center, 220, 1.5f);
		Box->AddChildToVerticalBox(Title)->SetHorizontalAlignment(HAlign_Center);

		UImage* Div = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Img_Hairline"));
		Div->SetBrush(MakeImageBrush(Tex.DividerDream, FVector2D(260.0f, 8.0f)));
		UVerticalBoxSlot* SDiv = Box->AddChildToVerticalBox(Div);
		SDiv->SetHorizontalAlignment(HAlign_Center);
		SDiv->SetPadding(FMargin(0.0f, 12.0f, 0.0f, 24.0f));

		AddModalButton(Tree, Box, TEXT("Btn_Continuar"), TEXT("CONTINUAR"), Tex, Fonts, true, 12.0f);
		AddModalButton(Tree, Box, TEXT("Btn_Reiniciar"), TEXT("REINICIAR"), Tex, Fonts, false, 10.0f);
		AddModalButton(Tree, Box, TEXT("Btn_Menu"), TEXT("MENU PRINCIPAL"), Tex, Fonts, false, 0.0f);

		AddOpacityAnim(WBP, TEXT("Anim_FadeIn"), Card, 0.0f, 1.0f, 0.16f);
		return FinishAndSaveWBP(WBP, TEXT("WBP_PauseMenu"));
	}

	bool BuildGameOver(const FTexCache& Tex, const FFontCache& Fonts)
	{
		UWidgetBlueprint* WBP = PrepareWidgetBlueprint(TEXT("/Game/UI/WBP_GameOver.WBP_GameOver"), UProjetoGameOverWidget::StaticClass());
		if (!WBP || !WBP->WidgetTree) return false;
		UWidgetTree* Tree = WBP->WidgetTree;

		UCanvasPanel* Root = BuildModalBackdrop(Tree, Tex, FLinearColor(0.36f, 0.08f, 0.12f, 0.94f));
		UBorder* Card = nullptr;
		UVerticalBox* Box = AddFramedCenteredCard(Tree, Root, Tex, Card);

		UTextBlock* Title = MakeText(Tree, TEXT("Txt_Titulo"), TEXT("FIM DE JOGO"), Fonts.Display, 42, ColCrimson, ETextJustify::Center, 180, 1.5f);
		Box->AddChildToVerticalBox(Title)->SetHorizontalAlignment(HAlign_Center);

		UImage* Div = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Img_Hairline"));
		Div->SetBrush(MakeImageBrush(Tex.DividerDream, FVector2D(280.0f, 8.0f)));
		UVerticalBoxSlot* SDiv = Box->AddChildToVerticalBox(Div);
		SDiv->SetHorizontalAlignment(HAlign_Center);
		SDiv->SetPadding(FMargin(0.0f, 12.0f, 0.0f, 18.0f));

		UWidget* StatsRow = MakeIconStatsRow(Tree, Tex, Fonts, TEXT("0 / 0"));
		UVerticalBoxSlot* SStats = Box->AddChildToVerticalBox(StatsRow);
		SStats->SetHorizontalAlignment(HAlign_Center);
		SStats->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 26.0f));

		AddModalButton(Tree, Box, TEXT("Btn_Tentar"), TEXT("TENTAR NOVAMENTE"), Tex, Fonts, true, 12.0f);
		AddModalButton(Tree, Box, TEXT("Btn_Menu"), TEXT("MENU PRINCIPAL"), Tex, Fonts, false, 0.0f);

		AddOpacityAnim(WBP, TEXT("Anim_FadeIn"), Card, 0.0f, 1.0f, 0.28f);
		return FinishAndSaveWBP(WBP, TEXT("WBP_GameOver"));
	}

	bool BuildVictory(const FTexCache& Tex, const FFontCache& Fonts)
	{
		UWidgetBlueprint* WBP = PrepareWidgetBlueprint(TEXT("/Game/UI/WBP_Victory.WBP_Victory"), UProjetoVictoryWidget::StaticClass());
		if (!WBP || !WBP->WidgetTree) return false;
		UWidgetTree* Tree = WBP->WidgetTree;

		UCanvasPanel* Root = BuildModalBackdrop(Tree, Tex, FLinearColor(0.24f, 0.16f, 0.34f, 0.92f));
		UBorder* Card = nullptr;
		UVerticalBox* Box = AddFramedCenteredCard(Tree, Root, Tex, Card);

		UImage* Crest = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Img_VictoryCrest"));
		Crest->SetBrush(MakeImageBrush(Tex.TitleCrest, FVector2D(96.0f, 48.0f)));
		Box->AddChildToVerticalBox(Crest)->SetHorizontalAlignment(HAlign_Center);

		UTextBlock* Title = MakeText(Tree, TEXT("Txt_Titulo"), TEXT("VITÓRIA"), Fonts.Display, 46, ColGold, ETextJustify::Center, 240, 1.5f);
		Box->AddChildToVerticalBox(Title)->SetHorizontalAlignment(HAlign_Center);

		UImage* Div = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Img_Hairline"));
		Div->SetBrush(MakeImageBrush(Tex.DividerDream, FVector2D(280.0f, 8.0f)));
		UVerticalBoxSlot* SDiv = Box->AddChildToVerticalBox(Div);
		SDiv->SetHorizontalAlignment(HAlign_Center);
		SDiv->SetPadding(FMargin(0.0f, 12.0f, 0.0f, 18.0f));

		UWidget* StatsRow = MakeIconStatsRow(Tree, Tex, Fonts, TEXT("0"));
		UVerticalBoxSlot* SStats = Box->AddChildToVerticalBox(StatsRow);
		SStats->SetHorizontalAlignment(HAlign_Center);
		SStats->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 26.0f));

		AddModalButton(Tree, Box, TEXT("Btn_JogarNovamente"), TEXT("JOGAR NOVAMENTE"), Tex, Fonts, true, 12.0f);
		AddModalButton(Tree, Box, TEXT("Btn_Menu"), TEXT("MENU PRINCIPAL"), Tex, Fonts, false, 0.0f);

		AddOpacityAnim(WBP, TEXT("Anim_FadeIn"), Card, 0.0f, 1.0f, 0.28f);
		return FinishAndSaveWBP(WBP, TEXT("WBP_Victory"));
	}
}

UProjetoBuildUICommandlet::UProjetoBuildUICommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
}

int32 UProjetoBuildUICommandlet::Main(const FString& Params)
{
	FTexCache Tex;
	Tex.ScrimLeft = ImportUITexture(TEXT("T_UI_Scrim_Left"), PngDir / TEXT("T_UI_Scrim_Left.png"), TF_Bilinear);
	Tex.VigRadial = ImportUITexture(TEXT("T_UI_Vignette_Radial"), PngDir / TEXT("T_UI_Vignette_Radial.png"), TF_Bilinear);
	Tex.HudPill = ImportUITexture(TEXT("T_UI_HudPill"), PngDir / TEXT("T_UI_HudPill.png"), TF_Nearest);
	Tex.HudPillGold = ImportUITexture(TEXT("T_UI_HudPill_Gold"), PngDir / TEXT("T_UI_HudPill_Gold.png"), TF_Nearest);
	Tex.MenuPanel = ImportUITexture(TEXT("T_UI_MenuPanel"), PngDir / TEXT("T_UI_MenuPanel.png"), TF_Nearest);
	Tex.DividerDream = ImportUITexture(TEXT("T_UI_Divider_Dream"), PngDir / TEXT("T_UI_Divider_Dream.png"), TF_Bilinear);
	Tex.TitleCrest = ImportUITexture(TEXT("T_UI_TitleCrest"), PngDir / TEXT("T_UI_TitleCrest.png"), TF_Nearest);
	Tex.BtnNorm = ImportUITexture(TEXT("T_UI_Btn_Norm"), PngDir / TEXT("T_UI_Btn_Norm.png"), TF_Nearest);
	Tex.BtnHov = ImportUITexture(TEXT("T_UI_Btn_Hov"), PngDir / TEXT("T_UI_Btn_Hov.png"), TF_Nearest);
	Tex.BtnPrs = ImportUITexture(TEXT("T_UI_Btn_Prs"), PngDir / TEXT("T_UI_Btn_Prs.png"), TF_Nearest);
	Tex.BtnPrimNorm = ImportUITexture(TEXT("T_UI_Btn_Prim_Norm"), PngDir / TEXT("T_UI_Btn_Prim_Norm.png"), TF_Nearest);
	Tex.BtnPrimHov = ImportUITexture(TEXT("T_UI_Btn_Prim_Hov"), PngDir / TEXT("T_UI_Btn_Prim_Hov.png"), TF_Nearest);
	Tex.BtnPrimPrs = ImportUITexture(TEXT("T_UI_Btn_Prim_Prs"), PngDir / TEXT("T_UI_Btn_Prim_Prs.png"), TF_Nearest);
	Tex.KeycapClean = ImportUITexture(TEXT("T_UI_Keycap"), PngDir / TEXT("T_UI_Keycap.png"), TF_Nearest);
	Tex.HeartFull = ImportUITexture(TEXT("T_UI_Icon_Heart_Full"), PngDir / TEXT("T_UI_Icon_Heart_Full.png"), TF_Nearest);
	Tex.HeartEmpty = ImportUITexture(TEXT("T_UI_Icon_Heart_Empty"), PngDir / TEXT("T_UI_Icon_Heart_Empty.png"), TF_Nearest);
	Tex.IconCoin = ImportUITexture(TEXT("T_UI_Icon_Coin_Clean"), PngDir / TEXT("T_UI_Icon_Coin.png"), TF_Nearest);
	Tex.IconSkull = ImportUITexture(TEXT("T_UI_Icon_Skull_Clean"), PngDir / TEXT("T_UI_Icon_Skull.png"), TF_Nearest);
	Tex.IconGate = ImportUITexture(TEXT("T_UI_Icon_Gate_Clean"), PngDir / TEXT("T_UI_Icon_Gate.png"), TF_Nearest);
	Tex.SpeechBubble = ImportUITexture(TEXT("T_UI_SpeechBubble"), PngDir / TEXT("T_UI_SpeechBubble.png"), TF_Nearest);
	Tex.SpeechTail = ImportUITexture(TEXT("T_UI_SpeechTail"), PngDir / TEXT("T_UI_SpeechTail.png"), TF_Nearest);

	if (!Tex.ScrimLeft || !Tex.HudPill || !Tex.MenuPanel || !Tex.BtnNorm || !Tex.HeartFull || !Tex.IconCoin || !Tex.IconSkull || !Tex.IconGate || !Tex.SpeechBubble)
	{
		UE_LOG(LogTemp, Error, TEXT("ProjetoBuildUI: Missing required UI v3 textures"));
		return 1;
	}

	FFontCache Fonts;
	Fonts.Display = CreateInlineRuntimeFont(TEXT("F_Display_Cinzel"), FontDir / TEXT("Cinzel-Bold.ttf"), 32);
	Fonts.Body = CreateInlineRuntimeFont(TEXT("F_UI_Body"), FontDir / TEXT("AlegreyaSans-Bold.ttf"), 18);

	if (!Fonts.Display || !Fonts.Body)
	{
		UE_LOG(LogTemp, Error, TEXT("ProjetoBuildUI: Failed creating inline fonts"));
		return 1;
	}

	if (!BuildMainMenu(Tex, Fonts)) return 1;
	if (!BuildHUD(Tex, Fonts)) return 1;
	if (!BuildPauseMenu(Tex, Fonts)) return 1;
	if (!BuildGameOver(Tex, Fonts)) return 1;
	if (!BuildVictory(Tex, Fonts)) return 1;

	if (UBlueprint* MenuGM = LoadObject<UBlueprint>(nullptr, TEXT("/Game/blueprints/GM_MainMenu.GM_MainMenu")))
	{
		if (FClassProperty* Prop = FindFProperty<FClassProperty>(AProjetoMainMenuGameMode::StaticClass(), TEXT("MainMenuWidgetClass")))
		{
			UObject* CDO = MenuGM->GeneratedClass->GetDefaultObject();
			Prop->SetObjectPropertyValue_InContainer(CDO, LoadClass<UUserWidget>(nullptr, TEXT("/Game/UI/WBP_MainMenu.WBP_MainMenu_C")));
		}
		FKismetEditorUtilities::CompileBlueprint(MenuGM);
		SavePkg(MenuGM);
	}
	if (UBlueprint* RatinhoBP = LoadObject<UBlueprint>(nullptr, TEXT("/Game/blueprints/ratinho_bp.ratinho_bp")))
	{
		if (ARatinhoCharacter* CDO = Cast<ARatinhoCharacter>(RatinhoBP->GeneratedClass->GetDefaultObject()))
		{
			CDO->HUDWidgetClass = LoadClass<UUserWidget>(nullptr, TEXT("/Game/UI/WBP_HUD.WBP_HUD_C"));
			CDO->PauseWidgetClass = LoadClass<UUserWidget>(nullptr, TEXT("/Game/UI/WBP_PauseMenu.WBP_PauseMenu_C"));
			CDO->GameOverWidgetClass = LoadClass<UUserWidget>(nullptr, TEXT("/Game/UI/WBP_GameOver.WBP_GameOver_C"));
		}
		FKismetEditorUtilities::CompileBlueprint(RatinhoBP);
		PreserveNativeCDOComponents(RatinhoBP);
		SavePkg(RatinhoBP);
	}
	if (UBlueprint* GateBP = LoadObject<UBlueprint>(nullptr, TEXT("/Game/blueprints/gate_bp.gate_bp")))
	{
		if (AGateActor* CDO = Cast<AGateActor>(GateBP->GeneratedClass->GetDefaultObject()))
		{
			CDO->VictoryWidgetClass = LoadClass<UUserWidget>(nullptr, TEXT("/Game/UI/WBP_Victory.WBP_Victory_C"));
		}
		FKismetEditorUtilities::CompileBlueprint(GateBP);
		PreserveNativeCDOComponents(GateBP);
		SavePkg(GateBP);
	}

	UE_LOG(LogTemp, Display, TEXT("ProjetoBuildUI: COMPLETE (21 pixel-gothic UI textures + 2 inline fonts + 5 WBP_* widgets)"));
	return 0;
}
