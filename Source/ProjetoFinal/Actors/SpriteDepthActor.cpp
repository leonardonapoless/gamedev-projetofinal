#include "Actors/SpriteDepthActor.h"

#include "Components/SceneComponent.h"
#include "PaperSprite.h"
#include "PaperSpriteComponent.h"
#include "UObject/ConstructorHelpers.h"

ASpriteDepthActor::ASpriteDepthActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultSceneRoot"));
	RootComponent = SceneRoot;

	static ConstructorHelpers::FObjectFinder<UPaperSprite> DefaultSpriteFinder(TEXT("/Game/sprites/straw-house_Sprite_0.straw-house_Sprite_0"));
	if (DefaultSpriteFinder.Succeeded())
	{
		Sprite = DefaultSpriteFinder.Object;
	}
}

void ASpriteDepthActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RebuildSprites();
}

void ASpriteDepthActor::BeginPlay()
{
	Super::BeginPlay();
	RebuildSprites();
}

void ASpriteDepthActor::RefreshDepthSprites()
{
	RebuildSprites();
}

void ASpriteDepthActor::RebuildSprites()
{
	TInlineComponentArray<UPaperSpriteComponent*> ExistingSprites;
	GetComponents(ExistingSprites);
	for (UPaperSpriteComponent* Comp : ExistingSprites)
	{
		if (IsValid(Comp))
		{
			Comp->DestroyComponent();
		}
	}
	SpawnedSprites.Empty();

	if (!IsValid(SceneRoot) || !IsValid(Sprite) || DepthQuantity < 0)
	{
		return;
	}

	const float DirSign = bStackBackward ? -1.0f : 1.0f;
	const float MaxIdx = static_cast<float>(FMath::Max(1, DepthQuantity));

	for (int32 Index = 0; Index <= DepthQuantity; ++Index)
	{
		UPaperSpriteComponent* SpriteComp = NewObject<UPaperSpriteComponent>(this, NAME_None, RF_Transient);
		if (!SpriteComp)
		{
			continue;
		}
		SpriteComp->SetSprite(Sprite);
		SpriteComp->SetRelativeLocation(FVector(0.0f, DirSign * static_cast<float>(Index) * DepthDistance, 0.0f));

		// Front slice stays crisp at full SpriteTint; receding slices darken slightly for convincing 3D side volume
		const float Shade = (Index == 0)
			? 1.0f
			: FMath::Lerp(0.92f, FMath::Clamp(BackSliceBrightness, 0.1f, 1.0f), static_cast<float>(Index) / MaxIdx);
		SpriteComp->SetSpriteColor(FLinearColor(
			SpriteTint.R * Shade,
			SpriteTint.G * Shade,
			SpriteTint.B * Shade,
			SpriteTint.A));

		SpriteComp->SetCollisionProfileName(TEXT("NoCollision"));
		SpriteComp->SetCastShadow(false);
		SpriteComp->SetupAttachment(SceneRoot);
		SpriteComp->RegisterComponent();
		SpawnedSprites.Add(SpriteComp);
	}
}
