#include "Actors/HazardActor.h"

#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "PaperSprite.h"
#include "PaperSpriteComponent.h"
#include "Player/RatinhoCharacter.h"
#include "UObject/ConstructorHelpers.h"

AHazardActor::AHazardActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultSceneRoot"));
	RootComponent = SceneRoot;

	HazardSprite = CreateDefaultSubobject<UPaperSpriteComponent>(TEXT("HazardSprite"));
	HazardSprite->SetupAttachment(SceneRoot);
	HazardSprite->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
	HazardSprite->SetRelativeScale3D(FVector(2.8f, 2.8f, 2.8f));
	HazardSprite->SetCollisionProfileName(TEXT("NoCollision"));

	static ConstructorHelpers::FObjectFinder<UPaperSprite> SpikeSpriteFinder(TEXT("/Game/ASSETS/Textures/spike-skull_Sprite.spike-skull_Sprite"));
	if (SpikeSpriteFinder.Succeeded())
	{
		HazardSprite->SetSprite(SpikeSpriteFinder.Object);
	}

	DamageBox = CreateDefaultSubobject<UBoxComponent>(TEXT("DamageBox"));
	DamageBox->SetupAttachment(SceneRoot);
	DamageBox->InitBoxExtent(FVector(64.0f, 36.0f, 26.0f));
	DamageBox->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	DamageBox->SetGenerateOverlapEvents(true);
}

void AHazardActor::BeginPlay()
{
	Super::BeginPlay();
	if (IsValid(DamageBox))
	{
		DamageBox->OnComponentBeginOverlap.AddDynamic(this, &AHazardActor::HandleBoxBeginOverlap);
	}
}

void AHazardActor::HandleBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!IsValid(OtherActor))
	{
		return;
	}
	if (ARatinhoCharacter* Player = Cast<ARatinhoCharacter>(OtherActor))
	{
		const float AwayY = (Player->GetActorLocation().Y >= GetActorLocation().Y) ? 1.0f : -1.0f;
		Player->TakeDamageHit(Damage, FVector(0.0f, AwayY * 320.0f, 540.0f));
	}
}