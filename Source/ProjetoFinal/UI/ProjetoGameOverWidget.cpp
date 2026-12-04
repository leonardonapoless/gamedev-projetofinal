#include "UI/ProjetoGameOverWidget.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Game/ProjetoGameplayGameMode.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Player/RatinhoCharacter.h"

void UProjetoGameOverWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Tentar)
	{
		Btn_Tentar->OnClicked.AddDynamic(this, &UProjetoGameOverWidget::HandleRetryClicked);
		RegisterButtonAudio(Btn_Tentar);
	}
	if (Btn_Menu)
	{
		Btn_Menu->OnClicked.AddDynamic(this, &UProjetoGameOverWidget::HandleMenuClicked);
		RegisterButtonAudio(Btn_Menu);
	}

	int32 Coins = 0;
	if (const ARatinhoCharacter* Player = Cast<ARatinhoCharacter>(GetOwningPlayerPawn()))
	{
		Coins = Player->GetCoins();
	}
	int32 Defeated = 0;
	int32 Total = 0;
	int32 TotalCoins = 0;
	if (const AProjetoGameplayGameMode* GM = Cast<AProjetoGameplayGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		Defeated = GM->GetEnemiesDefeated();
		Total = GM->GetTotalEnemies();
		TotalCoins = GM->GetTotalStageCoins();
	}

	if (Txt_CoinsValue)
	{
		if (TotalCoins > 0)
		{
			Txt_CoinsValue->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"), Coins, TotalCoins)));
		}
		else
		{
			Txt_CoinsValue->SetText(FText::AsNumber(Coins));
		}
	}
	if (Txt_EnemiesValue)
	{
		Txt_EnemiesValue->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"), Defeated, Total)));
	}
}

UWidget* UProjetoGameOverWidget::GetInitialFocusWidget() const
{
	return Btn_Tentar ? static_cast<UWidget*>(Btn_Tentar) : Super::GetInitialFocusWidget();
}

FReply UProjetoGameOverWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape || InKeyEvent.GetKey() == EKeys::Virtual_Back)
	{
		HandleMenuClicked();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UProjetoGameOverWidget::NativeDestruct()
{
	if (Btn_Tentar) Btn_Tentar->OnClicked.RemoveDynamic(this, &UProjetoGameOverWidget::HandleRetryClicked);
	if (Btn_Menu) Btn_Menu->OnClicked.RemoveDynamic(this, &UProjetoGameOverWidget::HandleMenuClicked);
	Super::NativeDestruct();
}

void UProjetoGameOverWidget::HandleRetryClicked()
{
	PlayButtonClickSFX();
	const FName CurrentLevel(*UGameplayStatics::GetCurrentLevelName(this, true));
	UGameplayStatics::OpenLevel(this, CurrentLevel, true);
}

void UProjetoGameOverWidget::HandleMenuClicked()
{
	PlayButtonClickSFX();
	UGameplayStatics::OpenLevel(this, MainMenuLevelName, true);
}
