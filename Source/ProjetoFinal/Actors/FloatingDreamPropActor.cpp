#include "Actors/FloatingDreamPropActor.h"

#include "Components/SceneComponent.h"
#include "PaperSprite.h"
#include "PaperSpriteComponent.h"

AFloatingDreamPropActor::AFloatingDreamPropActor()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultSceneRoot"));
	RootComponent = SceneRoot;

	SpriteComp = CreateDefaultSubobject<UPaperSpriteComponent>(TEXT("SpriteComp"));
	SpriteComp->SetupAttachment(SceneRoot);
	SpriteComp->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
	SpriteComp->SetCollisionProfileName(TEXT("NoCollision"));
}

void AFloatingDreamPropActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (IsValid(SpriteComp))
	{
		if (IsValid(Sprite))
		{
			SpriteComp->SetSprite(Sprite);
		}
		SpriteComp->SetSpriteColor(SpriteTint);
	}
}

void AFloatingDreamPropActor::BeginPlay()
{
	Super::BeginPlay();
	BaseZ = GetActorLocation().Z;
	if (IsValid(SpriteComp))
	{
		if (IsValid(Sprite))
		{
			SpriteComp->SetSprite(Sprite);
		}
		SpriteComp->SetSpriteColor(SpriteTint);
	}
}

void AFloatingDreamPropActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HoverAmplitude <= 0.0f || HoverSpeed <= 0.0f)
	{
		return;
	}
	HoverClock += DeltaSeconds;
	FVector Loc = GetActorLocation();
	Loc.Z = BaseZ + FMath::Sin(HoverClock * HoverSpeed + PhaseOffset) * HoverAmplitude;
	SetActorLocation(Loc, false);
}
