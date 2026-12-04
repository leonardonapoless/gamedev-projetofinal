#include "UI/ProjetoVictoryWidget.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Game/ProjetoGameInstance.h"
#include "Game/ProjetoGameplayGameMode.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Player/RatinhoCharacter.h"

void UProjetoVictoryWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_JogarNovamente)
	{
		Btn_JogarNovamente->OnClicked.AddDynamic(this, &UProjetoVictoryWidget::HandlePlayAgainClicked);
		RegisterButtonAudio(Btn_JogarNovamente);
	}
	if (Btn_Menu)
	{
		Btn_Menu->OnClicked.AddDynamic(this, &UProjetoVictoryWidget::HandleMenuClicked);
		RegisterButtonAudio(Btn_Menu);
	}

	int32 Coins = 0;
	int32 TotalCoins = 0;
	if (const ARatinhoCharacter* Player = Cast<ARatinhoCharacter>(GetOwningPlayerPawn()))
	{
		Coins = Player->GetCoins();
	}
	int32 Defeated = 0;
	if (const AProjetoGameplayGameMode* GM = Cast<AProjetoGameplayGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		Defeated = GM->GetEnemiesDefeated();
		TotalCoins = GM->GetTotalStageCoins();
	}
	if (const UProjetoGameInstance* GI = Cast<UProjetoGameInstance>(UGameplayStatics::GetGameInstance(this)))
	{
		if (GI->GetTotalRunCoins() > 0)
		{
			Coins = GI->GetTotalRunCoins();
		}
		if (GI->GetTotalRunEnemiesDefeated() > 0)
		{
			Defeated = GI->GetTotalRunEnemiesDefeated();
		}
	}

	if (Txt_CoinsValue)
	{
		Txt_CoinsValue->SetText(FText::AsNumber(Coins));
	}
	if (Txt_EnemiesValue)
	{
		Txt_EnemiesValue->SetText(FText::AsNumber(Defeated));
	}
}

UWidget* UProjetoVictoryWidget::GetInitialFocusWidget() const
{
	return Btn_JogarNovamente ? static_cast<UWidget*>(Btn_JogarNovamente) : Super::GetInitialFocusWidget();
}

FReply UProjetoVictoryWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape || InKeyEvent.GetKey() == EKeys::Virtual_Back)
	{
		HandleMenuClicked();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UProjetoVictoryWidget::NativeDestruct()
{
	if (Btn_JogarNovamente) Btn_JogarNovamente->OnClicked.RemoveDynamic(this, &UProjetoVictoryWidget::HandlePlayAgainClicked);
	if (Btn_Menu) Btn_Menu->OnClicked.RemoveDynamic(this, &UProjetoVictoryWidget::HandleMenuClicked);
	Super::NativeDestruct();
}

void UProjetoVictoryWidget::HandlePlayAgainClicked()
{
	PlayButtonClickSFX();
	if (UProjetoGameInstance* GI = Cast<UProjetoGameInstance>(UGameplayStatics::GetGameInstance(this)))
	{
		GI->ResetRunProgress();
	}
	UGameplayStatics::OpenLevel(this, FirstLevelName, true);
}

void UProjetoVictoryWidget::HandleMenuClicked()
{
	PlayButtonClickSFX();
	UGameplayStatics::OpenLevel(this, MainMenuLevelName, true);
}
