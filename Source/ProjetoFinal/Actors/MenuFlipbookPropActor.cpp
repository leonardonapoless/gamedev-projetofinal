#include "Actors/MenuFlipbookPropActor.h"

#include "Components/SceneComponent.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"

AMenuFlipbookPropActor::AMenuFlipbookPropActor()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultSceneRoot"));
	RootComponent = SceneRoot;

	FlipbookComp = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("FlipbookComp"));
	FlipbookComp->SetupAttachment(SceneRoot);
	FlipbookComp->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
	FlipbookComp->SetCollisionProfileName(TEXT("NoCollision"));
	FlipbookComp->SetCastShadow(false);
}

void AMenuFlipbookPropActor::ApplyFlipbookVisuals()
{
	if (!IsValid(FlipbookComp))
	{
		return;
	}
	if (IsValid(Flipbook))
	{
		FlipbookComp->SetFlipbook(Flipbook);
	}
	FlipbookComp->SetSpriteColor(SpriteTint);
	FlipbookComp->SetPlayRate(FMath::Max(0.05f, PlayRate));
	FlipbookComp->SetRelativeRotation(FRotator(0.0f, bFaceLeft ? -90.0f : 90.0f, 0.0f));
}

void AMenuFlipbookPropActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyFlipbookVisuals();
}

void AMenuFlipbookPropActor::BeginPlay()
{
	Super::BeginPlay();

	BaseLocation = GetActorLocation();
	ApplyFlipbookVisuals();

	if (IsValid(FlipbookComp))
	{
		FlipbookComp->SetLooping(true);
		FlipbookComp->Play();
	}

	const bool bNeedsMotion = (HoverAmplitude > KINDA_SMALL_NUMBER && HoverSpeed > KINDA_SMALL_NUMBER) ||
		(DriftAmplitudeY > KINDA_SMALL_NUMBER && DriftSpeedY > KINDA_SMALL_NUMBER);
	SetActorTickEnabled(bNeedsMotion);
}

void AMenuFlipbookPropActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	MotionClock += DeltaSeconds;

	FVector TargetLoc = BaseLocation;
	if (HoverAmplitude > KINDA_SMALL_NUMBER && HoverSpeed > KINDA_SMALL_NUMBER)
	{
		TargetLoc.Z += FMath::Sin(MotionClock * HoverSpeed + PhaseOffset) * HoverAmplitude;
	}

	if (DriftAmplitudeY > KINDA_SMALL_NUMBER && DriftSpeedY > KINDA_SMALL_NUMBER)
	{
		const float Angle = MotionClock * DriftSpeedY + PhaseOffset;
		TargetLoc.Y += FMath::Sin(Angle) * DriftAmplitudeY;

		if (bOrientToDrift && IsValid(FlipbookComp))
		{
			const float VelY = FMath::Cos(Angle);
			const bool bMovingLeft = (VelY < 0.0f);
			const bool bFlipYaw = (bMovingLeft != bFaceLeft);
			FlipbookComp->SetRelativeRotation(FRotator(0.0f, bFlipYaw ? -90.0f : 90.0f, 0.0f));
		}
	}

	SetActorLocation(TargetLoc, false);
}
