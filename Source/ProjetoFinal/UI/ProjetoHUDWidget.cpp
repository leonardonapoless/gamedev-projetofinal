#include "UI/ProjetoHUDWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/Border.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Game/ProjetoGameplayGameMode.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Player/RatinhoCharacter.h"
#include "TimerManager.h"

void UProjetoHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	bInitialCoinsSet = false;

	HeartFullTexture = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/Textures/T_UI_Icon_Heart_Full.T_UI_Icon_Heart_Full"));
	HeartEmptyTexture = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/Textures/T_UI_Icon_Heart_Empty.T_UI_Icon_Heart_Empty"));
	SkullTexture = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/Textures/T_UI_Icon_Skull_Clean.T_UI_Icon_Skull_Clean"));
	GateTexture = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/Textures/T_UI_Icon_Gate_Clean.T_UI_Icon_Gate_Clean"));
	PillDefaultTexture = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/Textures/T_UI_HudPill.T_UI_HudPill"));
	PillGoldTexture = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/Textures/T_UI_HudPill_Gold.T_UI_HudPill_Gold"));

	const FString LevelName = UGameplayStatics::GetCurrentLevelName(this, true).ToLower();

	if (AProjetoGameplayGameMode* GM = Cast<AProjetoGameplayGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		CachedGameMode = GM;
		GM->OnEnemiesRemainingChanged.AddDynamic(this, &UProjetoHUDWidget::HandleEnemiesChanged);
		GM->OnGateUnlockStateChanged.AddDynamic(this, &UProjetoHUDWidget::HandleGateStateChanged);
		GM->OnStageCoinsUpdated.AddDynamic(this, &UProjetoHUDWidget::HandleStageCoinsUpdated);

		if (Txt_Fase)
		{
			Txt_Fase->SetText(GM->GetStageDisplayName());
		}
		UpdateObjectiveDisplay(GM->GetRemainingEnemies());
		UpdateCoinDisplay(GM->GetCollectedStageCoins(), GM->GetTotalStageCoins(), GM->AreAllStageCoinsCollected());
	}
	else if (Txt_Fase)
	{
		if (LevelName.Contains(TEXT("villa")))
		{
			Txt_Fase->SetText(FText::FromString(TEXT("A VILA")));
		}
		else if (LevelName.Contains(TEXT("burgo")))
		{
			Txt_Fase->SetText(FText::FromString(TEXT("O BURGO")));
		}
		else if (LevelName.Contains(TEXT("castelo")))
		{
			Txt_Fase->SetText(FText::FromString(TEXT("O CASTELO")));
		}
	}

	int32 InitMaxHP = 1;
	if (ARatinhoCharacter* Player = Cast<ARatinhoCharacter>(GetOwningPlayerPawn()))
	{
		CachedPlayer = Player;
		Player->OnHealthChanged.AddDynamic(this, &UProjetoHUDWidget::HandleHealthChanged);
		Player->OnCoinsChanged.AddDynamic(this, &UProjetoHUDWidget::HandleCoinsChanged);
		InitMaxHP = Player->GetMaxHealth();
		HandleHealthChanged(Player->GetCurrentHealth(), InitMaxHP);
		HandleCoinsChanged(Player->GetCoins());
	}
	else
	{
		HandleHealthChanged(1, 1);
		HandleCoinsChanged(0);
	}
	bInitialCoinsSet = true;

	InitSpeechLines(LevelName, InitMaxHP);

	if (Box_StageBanner && GetWorld())
	{
		Box_StageBanner->SetVisibility(ESlateVisibility::HitTestInvisible);
		Box_StageBanner->SetRenderOpacity(1.0f);
		GetWorld()->GetTimerManager().SetTimer(StageBannerTimerHandle, this, &UProjetoHUDWidget::HideStageBanner, 2.4f, false);
	}
}

void UProjetoHUDWidget::NativeDestruct()
{
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(StageBannerTimerHandle);
	}
	if (CachedPlayer.IsValid())
	{
		CachedPlayer->OnHealthChanged.RemoveDynamic(this, &UProjetoHUDWidget::HandleHealthChanged);
		CachedPlayer->OnCoinsChanged.RemoveDynamic(this, &UProjetoHUDWidget::HandleCoinsChanged);
	}
	if (CachedGameMode.IsValid())
	{
		CachedGameMode->OnEnemiesRemainingChanged.RemoveDynamic(this, &UProjetoHUDWidget::HandleEnemiesChanged);
		CachedGameMode->OnGateUnlockStateChanged.RemoveDynamic(this, &UProjetoHUDWidget::HandleGateStateChanged);
		CachedGameMode->OnStageCoinsUpdated.RemoveDynamic(this, &UProjetoHUDWidget::HandleStageCoinsUpdated);
	}
	Super::NativeDestruct();
}

void UProjetoHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	UpdateSpeechBubble(InDeltaTime);
}

void UProjetoHUDWidget::InitSpeechLines(const FString& LevelName, int32 PlayerMaxHealth)
{
	SpeechLines.Reset();
	if (LevelName.Contains(TEXT("villa")))
	{
		SpeechLines.Add(TEXT("A grama tá em 144p; o boleto continua em 4K. Nem o sonho me respeita."));
		SpeechLines.Add(TEXT("100% das moedas da Vila e do Burgo = +1 vida. Bico sem carteira assinada, pagamento em espécie. Literalmente."));
	}
	else if (LevelName.Contains(TEXT("burgo")))
	{
		SpeechLines.Add(TEXT("Um cachorro pegando fogo e a prefeitura postando \"estamos acompanhando\". O Burgo é realista demais pra um sonho."));
		SpeechLines.Add(TEXT("Perdi no cardio pra um esqueleto sem músculo. Vou abrir reclamação na academia da morte."));
	}
	else if (LevelName.Contains(TEXT("castelo")))
	{
		if (PlayerMaxHealth >= 2)
		{
			SpeechLines.Add(TEXT("Dois corações. A autoestima tá em modo boss; a competência segue no modo demonstração."));
			SpeechLines.Add(TEXT("Ogros na frente. Não aceitam argumento, só pancada. Finalmente um debate com regras claras."));
		}
		else
		{
			SpeechLines.Add(TEXT("Boss final com 1 coração. Se eu morrer, foi hitbox; se vencer, sempre soube. A nota oficial já tá pronta."));
			SpeechLines.Add(TEXT("Plano A: desviar. Plano B: culpar o controle. Plano C: postar \"foi ironia\" e bloquear o boss."));
		}
	}

	CurrentSpeechIndex = 0;
	TypedCharCount = 0;
	SpeechTypeAccum = 0.0f;
	SpeechBobClock = 0.0f;
	SpeechPhaseTimer = 0.08f;
	SpeechPhase = (SpeechLines.Num() > 0) ? ESpeechPhase::Delay : ESpeechPhase::Done;

	if (Panel_SpeechBubble)
	{
		Panel_SpeechBubble->SetVisibility(ESlateVisibility::Collapsed);
		Panel_SpeechBubble->SetRenderOpacity(0.0f);
	}
	if (Img_SpeechTail)
	{
		Img_SpeechTail->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UProjetoHUDWidget::UpdateSpeechBubble(float DeltaSeconds)
{
	if (!Panel_SpeechBubble || !Txt_SpeechBubble || SpeechPhase == ESpeechPhase::Done)
	{
		return;
	}

	ARatinhoCharacter* Player = CachedPlayer.Get();
	APlayerController* PC = GetOwningPlayer();
	if (!Player || Player->IsDead() || !PC || UGameplayStatics::IsGamePaused(this))
	{
		Panel_SpeechBubble->SetVisibility(ESlateVisibility::Collapsed);
		if (Img_SpeechTail) Img_SpeechTail->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	SpeechBobClock += DeltaSeconds;

	if (SpeechPhase == ESpeechPhase::Delay)
	{
		SpeechPhaseTimer -= DeltaSeconds;
		if (SpeechPhaseTimer <= 0.0f)
		{
			SpeechPhase = ESpeechPhase::Typing;
			const FString& Line = SpeechLines[CurrentSpeechIndex];
			TypedCharCount = FMath::Min(1, Line.Len());
			SpeechTypeAccum = static_cast<float>(TypedCharCount);
			Txt_SpeechBubble->SetText(FText::FromString(Line.Left(TypedCharCount)));
			Panel_SpeechBubble->SetVisibility(ESlateVisibility::HitTestInvisible);
			Panel_SpeechBubble->SetRenderOpacity(1.0f);
			if (Img_SpeechTail)
			{
				Img_SpeechTail->SetVisibility(ESlateVisibility::HitTestInvisible);
				Img_SpeechTail->SetRenderOpacity(1.0f);
			}
		}
	}
	else if (SpeechPhase == ESpeechPhase::Typing)
	{
		const FString& Line = SpeechLines[CurrentSpeechIndex];
		SpeechTypeAccum += DeltaSeconds * 44.0f;
		const int32 TargetChars = FMath::Min(Line.Len(), FMath::FloorToInt(SpeechTypeAccum));
		if (TargetChars != TypedCharCount)
		{
			TypedCharCount = TargetChars;
			Txt_SpeechBubble->SetText(FText::FromString(Line.Left(TypedCharCount)));
		}
		if (TypedCharCount >= Line.Len())
		{
			SpeechPhase = ESpeechPhase::Hold;
			SpeechPhaseTimer = (CurrentSpeechIndex == 0) ? 5.0f : 5.8f;
		}
	}
	else if (SpeechPhase == ESpeechPhase::Hold)
	{
		SpeechPhaseTimer -= DeltaSeconds;
		if (SpeechPhaseTimer <= 0.0f)
		{
			if (CurrentSpeechIndex + 1 < SpeechLines.Num())
			{
				++CurrentSpeechIndex;
				SpeechPhase = ESpeechPhase::Typing;
				const FString& NextLine = SpeechLines[CurrentSpeechIndex];
				TypedCharCount = FMath::Min(1, NextLine.Len());
				SpeechTypeAccum = static_cast<float>(TypedCharCount);
				Txt_SpeechBubble->SetText(FText::FromString(NextLine.Left(TypedCharCount)));
			}
			else
			{
				SpeechPhase = ESpeechPhase::FadeOut;
				SpeechPhaseTimer = 0.40f;
			}
		}
	}
	else if (SpeechPhase == ESpeechPhase::FadeOut)
	{
		SpeechPhaseTimer -= DeltaSeconds;
		const float Opacity = FMath::Clamp(SpeechPhaseTimer / 0.40f, 0.0f, 1.0f);
		Panel_SpeechBubble->SetRenderOpacity(Opacity);
		if (Img_SpeechTail) Img_SpeechTail->SetRenderOpacity(Opacity);
		if (SpeechPhaseTimer <= 0.0f)
		{
			SpeechPhase = ESpeechPhase::Done;
			Panel_SpeechBubble->SetVisibility(ESlateVisibility::Collapsed);
			if (Img_SpeechTail) Img_SpeechTail->SetVisibility(ESlateVisibility::Collapsed);
			return;
		}
	}

	if (Panel_SpeechBubble->GetVisibility() != ESlateVisibility::Collapsed)
	{
		FVector2D ViewportPos;
		const FVector HeadWorldPos = Player->GetActorLocation() + FVector(0.0f, 0.0f, 118.0f);
		if (UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(PC, HeadWorldPos, ViewportPos, false))
		{
			const FVector2D ViewportSize = UWidgetLayoutLibrary::GetViewportSize(this) / FMath::Max(0.25f, UWidgetLayoutLibrary::GetViewportScale(this));
			const float BobY = FMath::Sin(SpeechBobClock * 3.8f) * 3.5f;
			const float ActualHalfW = FMath::Max(90.0f, Panel_SpeechBubble->GetDesiredSize().X * 0.5f);
			const float HorizontalMargin = FMath::Max(190.0f, ActualHalfW) + 24.0f;
			const float ClampedX = FMath::Clamp(ViewportPos.X, HorizontalMargin, FMath::Max(HorizontalMargin, ViewportSize.X - HorizontalMargin));
			const float ClampedY = FMath::Clamp(ViewportPos.Y + BobY, 105.0f, FMath::Max(160.0f, ViewportSize.Y - 40.0f));

			if (UCanvasPanelSlot* BubbleSlot = Cast<UCanvasPanelSlot>(Panel_SpeechBubble->Slot))
			{
				BubbleSlot->SetPosition(FVector2D(ClampedX, ClampedY - 12.0f));
			}
			if (Img_SpeechTail)
			{
				if (UCanvasPanelSlot* TailSlot = Cast<UCanvasPanelSlot>(Img_SpeechTail->Slot))
				{
					// Point tail directly at character's head while staying cleanly within the bubble's flat bottom span.
					const float TailMargin = 28.0f;
					const float TailMinX = ClampedX - FMath::Max(0.0f, ActualHalfW - TailMargin);
					const float TailMaxX = ClampedX + FMath::Max(0.0f, ActualHalfW - TailMargin);
					const float TailX = FMath::Clamp(ViewportPos.X, TailMinX, TailMaxX);
					TailSlot->SetPosition(FVector2D(TailX, ClampedY - 15.5f));
				}
			}
		}
	}
}

void UProjetoHUDWidget::HandleHealthChanged(int32 CurrentHealth, int32 MaxHealth)
{
	UImage* Hearts[3] = { Img_Heart1, Img_Heart2, Img_Heart3 };
	const int32 VisibleSlots = FMath::Clamp(MaxHealth, 1, 3);
	for (int32 i = 0; i < 3; ++i)
	{
		if (!Hearts[i]) continue;
		if (i >= VisibleSlots)
		{
			Hearts[i]->SetVisibility(ESlateVisibility::Collapsed);
			continue;
		}
		Hearts[i]->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		const bool bFilled = (i < CurrentHealth);
		UTexture2D* TargetTex = bFilled ? HeartFullTexture : HeartEmptyTexture;
		if (TargetTex)
		{
			Hearts[i]->SetBrushFromTexture(TargetTex, false);
		}
		Hearts[i]->SetColorAndOpacity(bFilled ? FLinearColor::White : FLinearColor(0.85f, 0.85f, 0.95f, 0.70f));
	}
}

void UProjetoHUDWidget::HandleCoinsChanged(int32 NewCoins)
{
	int32 Total = NewCoins;
	bool bAll = false;
	if (CachedGameMode.IsValid())
	{
		Total = CachedGameMode->GetTotalStageCoins();
		bAll = CachedGameMode->AreAllStageCoinsCollected();
	}
	UpdateCoinDisplay(NewCoins, Total, bAll);
	if (bInitialCoinsSet && Anim_CoinPop)
	{
		PlayAnimation(Anim_CoinPop, 0.0f, 1, EUMGSequencePlayMode::Forward, 1.0f);
	}
}

void UProjetoHUDWidget::HandleStageCoinsUpdated(int32 Collected, int32 Total, bool bAllCollected)
{
	UpdateCoinDisplay(Collected, Total, bAllCollected);
}

void UProjetoHUDWidget::UpdateCoinDisplay(int32 Collected, int32 Total, bool bAllCollected)
{
	if (Txt_Moedas)
	{
		if (Total > 0)
		{
			Txt_Moedas->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"), Collected, Total)));
		}
		else
		{
			Txt_Moedas->SetText(FText::AsNumber(Collected));
		}
		const FLinearColor GoldColor(0.98f, 0.84f, 0.34f, 1.0f);
		const FLinearColor BrightComplete(0.45f, 0.96f, 0.64f, 1.0f);
		Txt_Moedas->SetColorAndOpacity(FSlateColor(bAllCollected ? BrightComplete : GoldColor));
	}

	if (Border_Coins)
	{
		UTexture2D* TargetPill = bAllCollected ? PillGoldTexture : PillDefaultTexture;
		if (TargetPill)
		{
			FSlateBrush Brush = Border_Coins->Background;
			Brush.SetResourceObject(TargetPill);
			Border_Coins->SetBrush(Brush);
		}
	}
}

void UProjetoHUDWidget::HandleEnemiesChanged(int32 Remaining, int32 Total)
{
	UpdateObjectiveDisplay(Remaining);
}

void UProjetoHUDWidget::HandleGateStateChanged(bool bUnlocked, int32 CoinsHave, int32 CoinsNeeded, int32 EnemiesLeft)
{
	UpdateObjectiveDisplay(EnemiesLeft);
}

void UProjetoHUDWidget::UpdateObjectiveDisplay(int32 Remaining)
{
	const bool bUnlocked = (Remaining <= 0);
	const FLinearColor EmeraldColor(0.42f, 0.96f, 0.62f, 1.0f);
	const FLinearColor IvoryColor(0.96f, 0.94f, 0.89f, 1.0f);

	if (Img_ObjetivoIcon)
	{
		UTexture2D* TargetIcon = bUnlocked ? GateTexture : SkullTexture;
		if (TargetIcon)
		{
			Img_ObjetivoIcon->SetBrushFromTexture(TargetIcon, false);
		}
		Img_ObjetivoIcon->SetColorAndOpacity(FLinearColor::White);
	}

	if (Txt_Objetivo)
	{
		if (bUnlocked)
		{
			Txt_Objetivo->SetText(FText::FromString(TEXT("ABERTO")));
			Txt_Objetivo->SetColorAndOpacity(FSlateColor(EmeraldColor));
		}
		else
		{
			Txt_Objetivo->SetText(FText::AsNumber(Remaining));
			Txt_Objetivo->SetColorAndOpacity(FSlateColor(IvoryColor));
		}
	}
}

void UProjetoHUDWidget::HideStageBanner()
{
	if (!Box_StageBanner)
	{
		return;
	}
	if (Anim_StageBannerOut)
	{
		PlayAnimation(Anim_StageBannerOut, 0.0f, 1, EUMGSequencePlayMode::Forward, 1.0f);
	}
	else
	{
		Box_StageBanner->SetVisibility(ESlateVisibility::Collapsed);
	}
}
