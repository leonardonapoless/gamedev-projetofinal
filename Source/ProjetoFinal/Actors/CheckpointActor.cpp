#include "Actors/CheckpointActor.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Kismet/GameplayStatics.h"
#include "PaperSprite.h"
#include "PaperSpriteComponent.h"
#include "Player/RatinhoCharacter.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

ACheckpointActor::ACheckpointActor()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultSceneRoot"));
	RootComponent = SceneRoot;

	BrazierSprite = CreateDefaultSubobject<UPaperSpriteComponent>(TEXT("BrazierSprite"));
	BrazierSprite->SetupAttachment(SceneRoot);
	BrazierSprite->SetRelativeLocation(FVector(0.0f, 0.0f, 12.0f));
	BrazierSprite->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
	BrazierSprite->SetRelativeScale3D(FVector(1.85f, 1.85f, 1.85f));
	BrazierSprite->SetSpriteColor(FLinearColor(0.58f, 0.68f, 0.88f, 1.0f));
	BrazierSprite->SetCollisionProfileName(TEXT("NoCollision"));
	BrazierSprite->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UPaperSprite> BrazierFinder(TEXT("/Game/ASSETS/Overhaul/Sprites/S_CheckpointBrazier.S_CheckpointBrazier"));
	if (BrazierFinder.Succeeded())
	{
		BrazierSprite->SetSprite(BrazierFinder.Object);
	}
	else
	{
		static ConstructorHelpers::FObjectFinder<UPaperSprite> FallbackBrazierFinder(TEXT("/Game/ASSETS/Textures/fire-brazier_Sprite.fire-brazier_Sprite"));
		if (FallbackBrazierFinder.Succeeded())
		{
			BrazierSprite->SetSprite(FallbackBrazierFinder.Object);
		}
	}

	FlameLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("FlameLight"));
	FlameLight->SetupAttachment(SceneRoot);
	FlameLight->SetRelativeLocation(FVector(-40.0f, 0.0f, 45.0f));
	FlameLight->SetAttenuationRadius(360.0f);
	FlameLight->SetIntensity(1400.0f);
	FlameLight->SetLightColor(FLinearColor(0.45f, 0.62f, 0.95f, 1.0f), true);
	FlameLight->CastShadows = false;

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetupAttachment(SceneRoot);
	TriggerBox->InitBoxExtent(FVector(90.0f, 45.0f, 80.0f));
	TriggerBox->SetRelativeLocation(FVector(0.0f, 0.0f, 30.0f));
	TriggerBox->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	TriggerBox->SetGenerateOverlapEvents(true);

	static ConstructorHelpers::FObjectFinder<USoundBase> IgniteSFXFinder(TEXT("/Game/Audio/SC_SFX_Moeda.SC_SFX_Moeda"));
	if (IgniteSFXFinder.Succeeded())
	{
		SomIgnite = IgniteSFXFinder.Object;
	}
}

void ACheckpointActor::BeginPlay()
{
	Super::BeginPlay();
	if (IsValid(TriggerBox))
	{
		TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &ACheckpointActor::HandleTriggerOverlap);
	}
}

void ACheckpointActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bActivated && IsValid(FlameLight))
	{
		FlickerClock += DeltaSeconds;
		const float Pulse = 7200.0f + FMath::Sin(FlickerClock * 1.6f) * 160.0f;
		FlameLight->SetIntensity(Pulse);
	}
}

void ACheckpointActor::HandleTriggerOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bActivated || !IsValid(OtherActor))
	{
		return;
	}

	if (ARatinhoCharacter* Player = Cast<ARatinhoCharacter>(OtherActor))
	{
		if (Player->IsDead())
		{
			return;
		}
		bActivated = true;
		Player->SetCheckpointLocation(GetActorLocation() + FVector(0.0f, 0.0f, 48.0f));
		Player->Heal(1);
		Player->AddCameraTrauma(0.15f);

		if (IsValid(BrazierSprite))
		{
			BrazierSprite->SetSpriteColor(FLinearColor(1.0f, 0.92f, 0.72f, 1.0f));
		}
		if (IsValid(FlameLight))
		{
			FlameLight->SetLightColor(FLinearColor(1.0f, 0.68f, 0.22f, 1.0f), true);
			FlameLight->SetIntensity(7200.0f);
		}
		if (SomIgnite)
		{
			UGameplayStatics::PlaySound2D(this, SomIgnite, 0.85f, 1.30f, 0.0f, nullptr, nullptr, true);
		}
	}
}