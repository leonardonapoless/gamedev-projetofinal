#include "UI/ProjetoMenuWidgetBase.h"

#include "Animation/WidgetAnimation.h"
#include "Components/Button.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

UProjetoMenuWidgetBase::UProjetoMenuWidgetBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bIsFocusable = true;

	static ConstructorHelpers::FObjectFinder<USoundBase> ButtonSFXFinder(TEXT("/Game/Audio/SC_SFX_BotaoUI.SC_SFX_BotaoUI"));
	if (ButtonSFXFinder.Succeeded())
	{
		ButtonClickSFX = ButtonSFXFinder.Object;
		ButtonHoverSFX = ButtonSFXFinder.Object;
	}
}

UWidget* UProjetoMenuWidgetBase::GetInitialFocusWidget() const
{
	return const_cast<UProjetoMenuWidgetBase*>(this);
}

void UProjetoMenuWidgetBase::NativeConstruct()
{
	Super::NativeConstruct();

	if (Anim_FadeIn)
	{
		PlayAnimation(Anim_FadeIn, 0.0f, 1, EUMGSequencePlayMode::Forward, 1.0f);
	}
}

void UProjetoMenuWidgetBase::NativeDestruct()
{
	UnregisterAllButtonAudio();
	Super::NativeDestruct();
}

void UProjetoMenuWidgetBase::PlayButtonClickSFX() const
{
	if (ButtonClickSFX)
	{
		UGameplayStatics::PlaySound2D(this, ButtonClickSFX, 1.0f, 1.0f, 0.0f, nullptr, nullptr, true);
	}
}

void UProjetoMenuWidgetBase::HandleAnyButtonHovered()
{
	if (ButtonHoverSFX)
	{
		UGameplayStatics::PlaySound2D(this, ButtonHoverSFX, 0.35f, 1.15f, 0.0f, nullptr, nullptr, true);
	}
}

void UProjetoMenuWidgetBase::RegisterButtonAudio(UButton* Button)
{
	if (Button && !BoundAudioButtons.Contains(Button))
	{
		Button->OnHovered.AddDynamic(this, &UProjetoMenuWidgetBase::HandleAnyButtonHovered);
		BoundAudioButtons.Add(Button);
	}
}

void UProjetoMenuWidgetBase::UnregisterAllButtonAudio()
{
	for (UButton* Button : BoundAudioButtons)
	{
		if (IsValid(Button))
		{
			Button->OnHovered.RemoveDynamic(this, &UProjetoMenuWidgetBase::HandleAnyButtonHovered);
		}
	}
	BoundAudioButtons.Empty();
}
