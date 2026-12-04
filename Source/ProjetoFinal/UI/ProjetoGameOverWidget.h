#pragma once

#include "CoreMinimal.h"
#include "UI/ProjetoMenuWidgetBase.h"
#include "ProjetoGameOverWidget.generated.h"

class UButton;
class UTextBlock;

/** Minimal Game Over overlay with icon-paired coin & enemy counts. */
UCLASS(Abstract)
class PROJETOFINAL_API UProjetoGameOverWidget : public UProjetoMenuWidgetBase
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual UWidget* GetInitialFocusWidget() const override;

	UFUNCTION()
	void HandleRetryClicked();

	UFUNCTION()
	void HandleMenuClicked();

	UPROPERTY(meta=(BindWidget))
	UButton* Btn_Tentar = nullptr;

	UPROPERTY(meta=(BindWidget))
	UButton* Btn_Menu = nullptr;

	UPROPERTY(meta=(BindWidget))
	UTextBlock* Txt_CoinsValue = nullptr;

	UPROPERTY(meta=(BindWidget))
	UTextBlock* Txt_EnemiesValue = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Navigation")
	FName MainMenuLevelName = FName(TEXT("0-menu"));
};
