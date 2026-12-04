#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ProjetoMainMenuGameMode.generated.h"

class UUserWidget;

/** Game mode for the 0-menu level; creates the main menu widget and configures UI input. */
UCLASS()
class PROJETOFINAL_API AProjetoMainMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AProjetoMainMenuGameMode();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="UI")
	TSubclassOf<UUserWidget> MainMenuWidgetClass;

	UPROPERTY(Transient, BlueprintReadOnly, Category="UI")
	UUserWidget* ActiveMainMenuWidget = nullptr;
};
