#include "Actors/ProjetilActor.h"

#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"
#include "UObject/ConstructorHelpers.h"

AProjetilActor::AProjetilActor()
{
	PrimaryActorTick.bCanEverTick = false;
	InitialLifeSpan = 1.6f;

	Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	Sphere->InitSphereRadius(24.0f);
	Sphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Sphere->SetGenerateOverlapEvents(true);
	RootComponent = Sphere;

	PaperFlipbook = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("PaperFlipbook"));
	PaperFlipbook->SetupAttachment(RootComponent);
	PaperFlipbook->SetRelativeScale3D(FVector(2.2f, 2.2f, 2.2f));
	PaperFlipbook->SetCollisionProfileName(TEXT("NoCollision"));

	static ConstructorHelpers::FObjectFinder<UPaperFlipbook> FlipbookFinder(TEXT("/Game/sprites/projetil/projetil_fb.projetil_fb"));
	if (FlipbookFinder.Succeeded())
	{
		PaperFlipbook->SetFlipbook(FlipbookFinder.Object);
	}

	GlowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("GlowLight"));
	GlowLight->SetupAttachment(RootComponent);
	GlowLight->SetAttenuationRadius(260.0f);
	GlowLight->SetIntensity(3200.0f);
	GlowLight->SetLightColor(FLinearColor(1.0f, 0.65f, 0.25f, 1.0f), true);
	GlowLight->CastShadows = false;

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->InitialSpeed = 1220.0f;
	ProjectileMovement->MaxSpeed = 1220.0f;
	ProjectileMovement->ProjectileGravityScale = 0.0f;
	ProjectileMovement->bRotationFollowsVelocity = false;
}

void AProjetilActor::BeginPlay()
{
	Super::BeginPlay();
	if (IsValid(Sphere))
	{
		Sphere->OnComponentBeginOverlap.AddDynamic(this, &AProjetilActor::HandleSphereBeginOverlap);
	}
}

void AProjetilActor::HandleSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!IsValid(OtherComp) || OtherActor == GetOwner() || OtherActor == this)
	{
		return;
	}

	// Stop on solid blocking world walls/floors while still passing cleanly through triggers/pickups
	if (OtherComp->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block &&
		OtherComp->GetCollisionObjectType() == ECC_WorldStatic)
	{
		Destroy();
	}
}