#pragma once

#include "CoreMinimal.h"
#include "UI/ProjetoMenuWidgetBase.h"
#include "ProjetoMainMenuWidget.generated.h"

class UButton;
class UWidget;
class UWidgetAnimation;

/** Main menu screen with asymmetric live-world composition and keycap controls drawer. */
UCLASS(Abstract)
class PROJETOFINAL_API UProjetoMainMenuWidget : public UProjetoMenuWidgetBase
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual UWidget* GetInitialFocusWidget() const override;

	UFUNCTION()
	void HandlePlayClicked();

	UFUNCTION()
	void HandleControlsClicked();

	UFUNCTION()
	void HandleBackFromControlsClicked();

	UFUNCTION()
	void HandleQuitClicked();

	UPROPERTY(meta=(BindWidget))
	UButton* Btn_Jogar = nullptr;

	UPROPERTY(meta=(BindWidget))
	UButton* Btn_Controles = nullptr;

	UPROPERTY(meta=(BindWidget))
	UButton* Btn_Voltar = nullptr;

	UPROPERTY(meta=(BindWidget))
	UButton* Btn_Sair = nullptr;

	UPROPERTY(meta=(BindWidget))
	UWidget* Menu_VBox = nullptr;

	UPROPERTY(meta=(BindWidget))
	UWidget* Panel_Controles = nullptr;

	UPROPERTY(meta=(BindWidgetOptional))
	UWidget* Card_Border = nullptr;

	UPROPERTY(Transient, meta=(BindWidgetAnimOptional))
	UWidgetAnimation* Anim_ControlsToggle = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Navigation")
	FName FirstLevelName = FName(TEXT("1-villa"));

private:
	void SetControlsDrawerOpen(bool bOpen);
	bool bControlsOpen = false;
};
