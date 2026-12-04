#include "Actors/HealthPickupActor.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "Kismet/GameplayStatics.h"
#include "PaperSprite.h"
#include "PaperSpriteComponent.h"
#include "Player/RatinhoCharacter.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

AHealthPickupActor::AHealthPickupActor()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultSceneRoot"));
	RootComponent = SceneRoot;

	PickupSprite = CreateDefaultSubobject<UPaperSpriteComponent>(TEXT("PickupSprite"));
	PickupSprite->SetupAttachment(SceneRoot);
	PickupSprite->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
	PickupSprite->SetRelativeScale3D(FVector(2.4f, 2.4f, 2.4f));
	PickupSprite->SetSpriteColor(FLinearColor(1.0f, 0.26f, 0.38f, 1.0f));
	PickupSprite->SetCollisionProfileName(TEXT("NoCollision"));

	static ConstructorHelpers::FObjectFinder<UPaperSprite> RelicFinder(TEXT("/Game/ASSETS/Textures/castle-treasure_Sprite.castle-treasure_Sprite"));
	if (RelicFinder.Succeeded())
	{
		PickupSprite->SetSprite(RelicFinder.Object);
	}

	GlowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("GlowLight"));
	GlowLight->SetupAttachment(SceneRoot);
	GlowLight->SetAttenuationRadius(180.0f);
	GlowLight->SetIntensity(2200.0f);
	GlowLight->SetLightColor(FLinearColor(1.0f, 0.24f, 0.36f, 1.0f), true);
	GlowLight->CastShadows = false;

	Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	Sphere->SetupAttachment(SceneRoot);
	Sphere->InitSphereRadius(40.0f);
	Sphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Sphere->SetGenerateOverlapEvents(true);

	static ConstructorHelpers::FObjectFinder<USoundBase> HealSFXFinder(TEXT("/Game/Audio/SC_SFX_Moeda.SC_SFX_Moeda"));
	if (HealSFXFinder.Succeeded())
	{
		SomHeal = HealSFXFinder.Object;
	}
}

void AHealthPickupActor::BeginPlay()
{
	Super::BeginPlay();
	if (IsValid(Sphere))
	{
		Sphere->OnComponentBeginOverlap.AddDynamic(this, &AHealthPickupActor::HandleSphereOverlap);
	}
}

void AHealthPickupActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	BobClock += DeltaSeconds;
	if (IsValid(PickupSprite))
	{
		const float ZOff = FMath::Sin(BobClock * 3.5f) * 9.0f;
		const float Pulse = 2.4f + FMath::Sin(BobClock * 5.0f) * 0.14f;
		PickupSprite->SetRelativeLocation(FVector(0.0f, 0.0f, ZOff));
		PickupSprite->SetRelativeScale3D(FVector(Pulse, Pulse, Pulse));
	}
}

void AHealthPickupActor::HandleSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bCollected || !IsValid(OtherActor))
	{
		return;
	}

	if (ARatinhoCharacter* Player = Cast<ARatinhoCharacter>(OtherActor))
	{
		if (Player->Heal(1))
		{
			bCollected = true;
			if (SomHeal)
			{
				UGameplayStatics::PlaySound2D(this, SomHeal, 0.95f, 1.40f, 0.0f, nullptr, nullptr, true);
			}
			Destroy();
		}
	}
}