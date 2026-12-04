#include "Game/ProjetoMainMenuGameMode.h"

#include "Blueprint/UserWidget.h"
#include "Camera/CameraActor.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "UI/ProjetoMenuWidgetBase.h"
#include "UObject/ConstructorHelpers.h"

AProjetoMainMenuGameMode::AProjetoMainMenuGameMode()
{
	DefaultPawnClass = nullptr;
}

void AProjetoMainMenuGameMode::BeginPlay()
{
	Super::BeginPlay();

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC)
	{
		return;
	}

	for (TActorIterator<ACameraActor> It(GetWorld()); It; ++It)
	{
		ACameraActor* Cam = *It;
		if (IsValid(Cam))
		{
			PC->SetViewTargetWithBlend(Cam, 0.0f);
			if (Cam->GetName().Contains(TEXT("Menu")))
			{
				break;
			}
		}
	}

	if (!MainMenuWidgetClass)
	{
		MainMenuWidgetClass = LoadClass<UUserWidget>(nullptr, TEXT("/Game/UI/WBP_MainMenu.WBP_MainMenu_C"));
	}

	if (MainMenuWidgetClass)
	{
		ActiveMainMenuWidget = CreateWidget<UUserWidget>(PC, MainMenuWidgetClass);
		if (ActiveMainMenuWidget)
		{
			ActiveMainMenuWidget->AddToViewport(0);
		}
	}

	PC->bShowMouseCursor = true;
	FInputModeUIOnly InputMode;
	if (ActiveMainMenuWidget)
	{
		if (UProjetoMenuWidgetBase* MenuWidget = Cast<UProjetoMenuWidgetBase>(ActiveMainMenuWidget))
		{
			if (UWidget* FocusWidget = MenuWidget->GetInitialFocusWidget())
			{
				InputMode.SetWidgetToFocus(FocusWidget->TakeWidget());
			}
			else
			{
				InputMode.SetWidgetToFocus(ActiveMainMenuWidget->TakeWidget());
			}
		}
		else
		{
			InputMode.SetWidgetToFocus(ActiveMainMenuWidget->TakeWidget());
		}
	}
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	PC->SetInputMode(InputMode);
}
