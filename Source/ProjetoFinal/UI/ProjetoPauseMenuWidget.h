#pragma once

#include "CoreMinimal.h"
#include "UI/ProjetoMenuWidgetBase.h"
#include "ProjetoPauseMenuWidget.generated.h"

class UButton;

/** Pause overlay widget supporting Resume, Restart Stage, and Return to Main Menu. */
UCLASS(Abstract)
class PROJETOFINAL_API UProjetoPauseMenuWidget : public UProjetoMenuWidgetBase
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual UWidget* GetInitialFocusWidget() const override;

	UFUNCTION()
	void HandleContinueClicked();

	UFUNCTION()
	void HandleRestartClicked();

	UFUNCTION()
	void HandleMenuClicked();

	UPROPERTY(meta=(BindWidget))
	UButton* Btn_Continuar = nullptr;

	UPROPERTY(meta=(BindWidget))
	UButton* Btn_Reiniciar = nullptr;

	UPROPERTY(meta=(BindWidget))
	UButton* Btn_Menu = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Navigation")
	FName MainMenuLevelName = FName(TEXT("0-menu"));
};
