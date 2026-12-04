#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ProjetoHUDWidget.generated.h"

class AProjetoGameplayGameMode;
class ARatinhoCharacter;
class UBorder;
class UImage;
class UTextBlock;
class UTexture2D;
class UWidget;
class UWidgetAnimation;

/** Pixel-Gothic HUD: dynamic hearts (1 HP default, 2 HP bonus in Castelo), X/Y coin mastery badge, objective tracker, and player dreamcore speech bubble. */
UCLASS(Abstract)
class PROJETOFINAL_API UProjetoHUDWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION()
	void HandleHealthChanged(int32 CurrentHealth, int32 MaxHealth);

	UFUNCTION()
	void HandleCoinsChanged(int32 NewCoins);

	UFUNCTION()
	void HandleStageCoinsUpdated(int32 Collected, int32 Total, bool bAllCollected);

	UFUNCTION()
	void HandleEnemiesChanged(int32 Remaining, int32 Total);

	UFUNCTION()
	void HandleGateStateChanged(bool bUnlocked, int32 CoinsHave, int32 CoinsNeeded, int32 EnemiesLeft);

	void HideStageBanner();

	UPROPERTY(meta=(BindWidget))
	UImage* Img_Heart1 = nullptr;

	UPROPERTY(meta=(BindWidget))
	UImage* Img_Heart2 = nullptr;

	UPROPERTY(meta=(BindWidgetOptional))
	UImage* Img_Heart3 = nullptr;

	UPROPERTY(meta=(BindWidget))
	UImage* Img_ObjetivoIcon = nullptr;

	UPROPERTY(meta=(BindWidget))
	UTextBlock* Txt_Objetivo = nullptr;

	UPROPERTY(meta=(BindWidget))
	UImage* Img_Moeda = nullptr;

	UPROPERTY(meta=(BindWidget))
	UTextBlock* Txt_Moedas = nullptr;

	UPROPERTY(meta=(BindWidgetOptional))
	UBorder* Border_Coins = nullptr;

	UPROPERTY(meta=(BindWidget))
	UTextBlock* Txt_Fase = nullptr;

	UPROPERTY(meta=(BindWidgetOptional))
	UWidget* Box_StageBanner = nullptr;

	UPROPERTY(meta=(BindWidgetOptional))
	UBorder* Panel_SpeechBubble = nullptr;

	UPROPERTY(meta=(BindWidgetOptional))
	UTextBlock* Txt_SpeechBubble = nullptr;

	UPROPERTY(meta=(BindWidgetOptional))
	UImage* Img_SpeechTail = nullptr;

	UPROPERTY(Transient, meta=(BindWidgetAnimOptional))
	UWidgetAnimation* Anim_CoinPop = nullptr;

	UPROPERTY(Transient, meta=(BindWidgetAnimOptional))
	UWidgetAnimation* Anim_StageBannerOut = nullptr;

private:
	void UpdateObjectiveDisplay(int32 Remaining);
	void UpdateCoinDisplay(int32 Collected, int32 Total, bool bAllCollected);
	void InitSpeechLines(const FString& LevelName, int32 PlayerMaxHealth);
	void UpdateSpeechBubble(float DeltaSeconds);

	UPROPERTY()
	UTexture2D* HeartFullTexture = nullptr;

	UPROPERTY()
	UTexture2D* HeartEmptyTexture = nullptr;

	UPROPERTY()
	UTexture2D* SkullTexture = nullptr;

	UPROPERTY()
	UTexture2D* GateTexture = nullptr;

	UPROPERTY()
	UTexture2D* PillDefaultTexture = nullptr;

	UPROPERTY()
	UTexture2D* PillGoldTexture = nullptr;

	TWeakObjectPtr<ARatinhoCharacter> CachedPlayer;
	TWeakObjectPtr<AProjetoGameplayGameMode> CachedGameMode;
	FTimerHandle StageBannerTimerHandle;
	bool bInitialCoinsSet = false;

	// Intro speech bubble state
	TArray<FString> SpeechLines;
	int32 CurrentSpeechIndex = 0;
	int32 TypedCharCount = 0;
	float SpeechPhaseTimer = 0.0f;
	float SpeechTypeAccum = 0.0f;
	float SpeechBobClock = 0.0f;
	enum class ESpeechPhase : uint8 { Delay, Typing, Hold, FadeOut, Done };
	ESpeechPhase SpeechPhase = ESpeechPhase::Done;
};
