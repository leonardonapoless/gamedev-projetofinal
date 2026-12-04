#include "UI/ProjetoMainMenuWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Components/Button.h"
#include "Game/ProjetoGameInstance.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

void UProjetoMainMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	SetControlsDrawerOpen(false);

	if (Btn_Jogar)
	{
		Btn_Jogar->OnClicked.AddDynamic(this, &UProjetoMainMenuWidget::HandlePlayClicked);
		RegisterButtonAudio(Btn_Jogar);
	}
	if (Btn_Controles)
	{
		Btn_Controles->OnClicked.AddDynamic(this, &UProjetoMainMenuWidget::HandleControlsClicked);
		RegisterButtonAudio(Btn_Controles);
	}
	if (Btn_Voltar)
	{
		Btn_Voltar->OnClicked.AddDynamic(this, &UProjetoMainMenuWidget::HandleBackFromControlsClicked);
		RegisterButtonAudio(Btn_Voltar);
	}
	if (Btn_Sair)
	{
		Btn_Sair->OnClicked.AddDynamic(this, &UProjetoMainMenuWidget::HandleQuitClicked);
		RegisterButtonAudio(Btn_Sair);
	}
}

UWidget* UProjetoMainMenuWidget::GetInitialFocusWidget() const
{
	if (bControlsOpen && Btn_Voltar)
	{
		return Btn_Voltar;
	}
	return Btn_Jogar ? static_cast<UWidget*>(Btn_Jogar) : Super::GetInitialFocusWidget();
}

void UProjetoMainMenuWidget::NativeDestruct()
{
	if (Btn_Jogar) Btn_Jogar->OnClicked.RemoveDynamic(this, &UProjetoMainMenuWidget::HandlePlayClicked);
	if (Btn_Controles) Btn_Controles->OnClicked.RemoveDynamic(this, &UProjetoMainMenuWidget::HandleControlsClicked);
	if (Btn_Voltar) Btn_Voltar->OnClicked.RemoveDynamic(this, &UProjetoMainMenuWidget::HandleBackFromControlsClicked);
	if (Btn_Sair) Btn_Sair->OnClicked.RemoveDynamic(this, &UProjetoMainMenuWidget::HandleQuitClicked);
	Super::NativeDestruct();
}

FReply UProjetoMainMenuWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (bControlsOpen && (InKeyEvent.GetKey() == EKeys::Escape || InKeyEvent.GetKey() == EKeys::Virtual_Back))
	{
		PlayButtonClickSFX();
		SetControlsDrawerOpen(false);
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UProjetoMainMenuWidget::HandlePlayClicked()
{
	PlayButtonClickSFX();
	if (UProjetoGameInstance* GI = Cast<UProjetoGameInstance>(UGameplayStatics::GetGameInstance(this)))
	{
		GI->ResetRunProgress();
	}
	UGameplayStatics::OpenLevel(this, FirstLevelName, true);
}

void UProjetoMainMenuWidget::HandleControlsClicked()
{
	PlayButtonClickSFX();
	SetControlsDrawerOpen(true);
}

void UProjetoMainMenuWidget::HandleBackFromControlsClicked()
{
	PlayButtonClickSFX();
	SetControlsDrawerOpen(false);
}

void UProjetoMainMenuWidget::HandleQuitClicked()
{
	PlayButtonClickSFX();
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, false);
}

void UProjetoMainMenuWidget::SetControlsDrawerOpen(bool bOpen)
{
	bControlsOpen = bOpen;

	if (Card_Border)
	{
		Card_Border->SetVisibility(bOpen ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	}
	else if (Menu_VBox)
	{
		Menu_VBox->SetVisibility(bOpen ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	}

	if (Panel_Controles)
	{
		Panel_Controles->SetVisibility(bOpen ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}

	if (bOpen && Anim_ControlsToggle)
	{
		PlayAnimation(Anim_ControlsToggle, 0.0f, 1, EUMGSequencePlayMode::Forward, 1.0f);
	}

	if (bOpen && Btn_Voltar)
	{
		Btn_Voltar->SetKeyboardFocus();
	}
	else if (!bOpen && Btn_Controles)
	{
		Btn_Controles->SetKeyboardFocus();
	}
}
