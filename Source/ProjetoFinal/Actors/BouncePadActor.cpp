#include "Actors/BouncePadActor.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Kismet/GameplayStatics.h"
#include "PaperSprite.h"
#include "PaperSpriteComponent.h"
#include "Player/RatinhoCharacter.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

ABouncePadActor::ABouncePadActor()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultSceneRoot"));
	RootComponent = SceneRoot;

	PadSprite = CreateDefaultSubobject<UPaperSpriteComponent>(TEXT("PadSprite"));
	PadSprite->SetupAttachment(SceneRoot);
	PadSprite->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
	PadSprite->SetRelativeScale3D(FVector(1.4f, 1.4f, 1.4f));
	PadSprite->SetSpriteColor(FLinearColor(0.45f, 1.0f, 0.72f, 1.0f));
	PadSprite->SetCollisionProfileName(TEXT("NoCollision"));

	static ConstructorHelpers::FObjectFinder<UPaperSprite> PadSpriteFinder(TEXT("/Game/ASSETS/Textures/face-block_Sprite.face-block_Sprite"));
	if (PadSpriteFinder.Succeeded())
	{
		PadSprite->SetSprite(PadSpriteFinder.Object);
	}

	GlowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("GlowLight"));
	GlowLight->SetupAttachment(SceneRoot);
	GlowLight->SetRelativeLocation(FVector(-30.0f, 0.0f, 20.0f));
	GlowLight->SetAttenuationRadius(240.0f);
	GlowLight->SetIntensity(3600.0f);
	GlowLight->SetLightColor(FLinearColor(0.35f, 0.95f, 0.70f, 1.0f), true);
	GlowLight->CastShadows = false;

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetupAttachment(SceneRoot);
	TriggerBox->InitBoxExtent(FVector(64.0f, 38.0f, 28.0f));
	TriggerBox->SetRelativeLocation(FVector(0.0f, 0.0f, 10.0f));
	TriggerBox->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	TriggerBox->SetGenerateOverlapEvents(true);

	static ConstructorHelpers::FObjectFinder<USoundBase> JumpSFXFinder(TEXT("/Game/Audio/SC_SFX_Pulo.SC_SFX_Pulo"));
	if (JumpSFXFinder.Succeeded())
	{
		SomBounce = JumpSFXFinder.Object;
	}
}

void ABouncePadActor::BeginPlay()
{
	Super::BeginPlay();
	// Level instances can serialize the old component scale, so enforce the smaller in-game size.
	if (IsValid(PadSprite))
	{
		PadSprite->SetRelativeScale3D(FVector(1.4f, 1.4f, 1.4f));
	}
	if (IsValid(TriggerBox))
	{
		TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &ABouncePadActor::HandleTriggerOverlap);
	}
}

void ABouncePadActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	CooldownTimer = FMath::Max(0.0f, CooldownTimer - DeltaSeconds);

	SquashAnim = FMath::FInterpTo(SquashAnim, 1.0f, DeltaSeconds, 12.0f);
	if (IsValid(PadSprite))
	{
		PadSprite->SetRelativeScale3D(FVector(1.4f / FMath::Max(0.5f, SquashAnim), 1.4f, 1.4f * SquashAnim));
	}
}

void ABouncePadActor::HandleTriggerOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (CooldownTimer > 0.0f || !IsValid(OtherActor))
	{
		return;
	}

	if (ARatinhoCharacter* Player = Cast<ARatinhoCharacter>(OtherActor))
	{
		if (Player->IsDead())
		{
			return;
		}
		CooldownTimer = 0.18f;
		SquashAnim = 1.48f;

		Player->JumpCurrentCount = 0;
		Player->ResetAirDash();
		Player->LaunchCharacter(FVector(0.0f, 0.0f, LaunchVelocityZ), false, true);
		Player->TriggerSpriteSquash(0.78f, 1.32f);
		Player->AddCameraTrauma(0.22f);

		if (SomBounce)
		{
			UGameplayStatics::PlaySound2D(this, SomBounce, 0.95f, 1.35f, 0.0f, nullptr, nullptr, true);
		}
	}
}
