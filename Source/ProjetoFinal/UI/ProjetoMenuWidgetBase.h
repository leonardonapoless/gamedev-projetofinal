#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ProjetoMenuWidgetBase.generated.h"

class UButton;
class USoundBase;
class UWidgetAnimation;

/** Shared C++ base for menu/modal screens: button audio, focus, keyboard handling, and entrance fade. */
UCLASS(Abstract)
class PROJETOFINAL_API UProjetoMenuWidgetBase : public UUserWidget
{
	GENERATED_BODY()

public:
	UProjetoMenuWidgetBase(const FObjectInitializer& ObjectInitializer);
	virtual UWidget* GetInitialFocusWidget() const;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	void PlayButtonClickSFX() const;

	UFUNCTION()
	void HandleAnyButtonHovered();

	void RegisterButtonAudio(UButton* Button);
	void UnregisterAllButtonAudio();

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Audio")
	USoundBase* ButtonClickSFX = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Audio")
	USoundBase* ButtonHoverSFX = nullptr;

	UPROPERTY(Transient, meta=(BindWidgetAnimOptional))
	UWidgetAnimation* Anim_FadeIn = nullptr;

private:
	UPROPERTY(Transient)
	TArray<UButton*> BoundAudioButtons;
};
