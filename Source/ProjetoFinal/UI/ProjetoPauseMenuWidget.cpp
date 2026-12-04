#include "UI/ProjetoPauseMenuWidget.h"

#include "Components/Button.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Player/RatinhoCharacter.h"

void UProjetoPauseMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Continuar)
	{
		Btn_Continuar->OnClicked.AddDynamic(this, &UProjetoPauseMenuWidget::HandleContinueClicked);
		RegisterButtonAudio(Btn_Continuar);
	}
	if (Btn_Reiniciar)
	{
		Btn_Reiniciar->OnClicked.AddDynamic(this, &UProjetoPauseMenuWidget::HandleRestartClicked);
		RegisterButtonAudio(Btn_Reiniciar);
	}
	if (Btn_Menu)
	{
		Btn_Menu->OnClicked.AddDynamic(this, &UProjetoPauseMenuWidget::HandleMenuClicked);
		RegisterButtonAudio(Btn_Menu);
	}
}

void UProjetoPauseMenuWidget::NativeDestruct()
{
	if (Btn_Continuar) Btn_Continuar->OnClicked.RemoveDynamic(this, &UProjetoPauseMenuWidget::HandleContinueClicked);
	if (Btn_Reiniciar) Btn_Reiniciar->OnClicked.RemoveDynamic(this, &UProjetoPauseMenuWidget::HandleRestartClicked);
	if (Btn_Menu) Btn_Menu->OnClicked.RemoveDynamic(this, &UProjetoPauseMenuWidget::HandleMenuClicked);
	Super::NativeDestruct();
}

UWidget* UProjetoPauseMenuWidget::GetInitialFocusWidget() const
{
	return Btn_Continuar ? static_cast<UWidget*>(Btn_Continuar) : Super::GetInitialFocusWidget();
}

FReply UProjetoPauseMenuWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape || InKeyEvent.GetKey() == EKeys::Virtual_Back)
	{
		HandleContinueClicked();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UProjetoPauseMenuWidget::HandleContinueClicked()
{
	PlayButtonClickSFX();

	if (ARatinhoCharacter* Player = Cast<ARatinhoCharacter>(GetOwningPlayerPawn()))
	{
		Player->ResumeFromPause();
		return;
	}

	RemoveFromParent();
	UGameplayStatics::SetGamePaused(this, false);
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->bShowMouseCursor = false;
		FInputModeGameOnly InputMode;
		PC->SetInputMode(InputMode);
	}
}

void UProjetoPauseMenuWidget::HandleRestartClicked()
{
	PlayButtonClickSFX();
	UGameplayStatics::SetGamePaused(this, false);
	const FName CurrentLevel(*UGameplayStatics::GetCurrentLevelName(this, true));
	UGameplayStatics::OpenLevel(this, CurrentLevel, true);
}

void UProjetoPauseMenuWidget::HandleMenuClicked()
{
	PlayButtonClickSFX();
	UGameplayStatics::SetGamePaused(this, false);
	UGameplayStatics::OpenLevel(this, MainMenuLevelName, true);
}
