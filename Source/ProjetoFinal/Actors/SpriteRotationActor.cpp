#include "Actors/SpriteRotationActor.h"

#include "Components/SceneComponent.h"
#include "PaperSprite.h"
#include "PaperSpriteComponent.h"
#include "UObject/ConstructorHelpers.h"

ASpriteRotationActor::ASpriteRotationActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultSceneRoot"));
	RootComponent = SceneRoot;

	static ConstructorHelpers::FObjectFinder<UPaperSprite> DefaultSpriteFinder(TEXT("/Game/sprites/tree_Sprite_0.tree_Sprite_0"));
	if (DefaultSpriteFinder.Succeeded())
	{
		Sprite = DefaultSpriteFinder.Object;
	}
}

void ASpriteRotationActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RebuildSprites();
}

void ASpriteRotationActor::BeginPlay()
{
	Super::BeginPlay();
	RebuildSprites();
}

void ASpriteRotationActor::RebuildSprites()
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

	if (!IsValid(SceneRoot) || !IsValid(Sprite) || RotationQuantity < 0)
	{
		return;
	}

	// Never spawn intersecting rotated cards (causes Z-fighting & alpha-sort flicker); align cleanly facing -X with depth stagger
	const int32 Layers = FMath::Clamp(RotationQuantity + 1, 1, 3);
	for (int32 Index = 0; Index < Layers; ++Index)
	{
		UPaperSpriteComponent* SpriteComp = NewObject<UPaperSpriteComponent>(this, NAME_None, RF_Transient);
		if (!SpriteComp)
		{
			continue;
		}
		SpriteComp->SetSprite(Sprite);
		SpriteComp->SetRelativeLocation(FVector(static_cast<float>(Index) * 24.0f, static_cast<float>(Index) * 6.0f, 0.0f));
		SpriteComp->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
		SpriteComp->SetCollisionProfileName(TEXT("NoCollision"));
		SpriteComp->SetupAttachment(SceneRoot);
		SpriteComp->RegisterComponent();
		SpawnedSprites.Add(SpriteComp);
	}
}
