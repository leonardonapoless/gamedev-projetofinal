#include "Actors/MusicaFaseActor.h"

#include "Components/AudioComponent.h"
#include "Components/SceneComponent.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

AMusicaFaseActor::AMusicaFaseActor()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	MusicaFundo1 = CreateDefaultSubobject<UAudioComponent>(TEXT("MusicaFundo1"));
	MusicaFundo1->SetupAttachment(Root);
	MusicaFundo1->bAutoActivate = false;
	MusicaFundo1->bIsUISound = true;

	static ConstructorHelpers::FObjectFinder<USoundBase> DefaultMusicFinder(TEXT("/Game/Audio/SC_Musica_Villa.SC_Musica_Villa"));
	if (DefaultMusicFinder.Succeeded())
	{
		TrilhaSonora = DefaultMusicFinder.Object;
	}
}

void AMusicaFaseActor::BeginPlay()
{
	Super::BeginPlay();

	if (IsValid(TrilhaSonora) && MusicaFundo1)
	{
		MusicaFundo1->SetSound(TrilhaSonora);
		MusicaFundo1->SetVolumeMultiplier(Volume);
		MusicaFundo1->Play(0.0f);
	}
}
