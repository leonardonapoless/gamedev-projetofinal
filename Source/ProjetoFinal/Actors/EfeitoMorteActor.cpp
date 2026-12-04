#include "Actors/EfeitoMorteActor.h"

#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"
#include "UObject/ConstructorHelpers.h"

AEfeitoMorteActor::AEfeitoMorteActor()
{
	PrimaryActorTick.bCanEverTick = false;
	InitialLifeSpan = 0.55f;

	PaperFlipbook = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("PaperFlipbook"));
	PaperFlipbook->SetLooping(false);
	PaperFlipbook->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
	PaperFlipbook->SetRelativeScale3D(FVector(2.8f, 2.8f, 2.8f));
	PaperFlipbook->SetCollisionProfileName(TEXT("NoCollision"));
	RootComponent = PaperFlipbook;

	static ConstructorHelpers::FObjectFinder<UPaperFlipbook> FlipbookFinder(TEXT("/Game/ASSETS/Textures/EnemyDeath/enemy_death_fb.enemy_death_fb"));
	if (FlipbookFinder.Succeeded())
	{
		PaperFlipbook->SetFlipbook(FlipbookFinder.Object);
	}
}
