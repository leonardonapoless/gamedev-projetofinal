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

	for (int32 Index = 0; Index <= DepthQuantity; ++Index)
	{
		UPaperSpriteComponent* SpriteComp = NewObject<UPaperSpriteComponent>(this, NAME_None, RF_Transient);
		if (!SpriteComp)
		{
			continue;
		}
		SpriteComp->SetSprite(Sprite);
		SpriteComp->SetRelativeLocation(FVector(0.0f, static_cast<float>(Index) * DepthDistance, 0.0f));
		SpriteComp->SetCollisionProfileName(TEXT("NoCollision"));
		SpriteComp->SetupAttachment(SceneRoot);
		SpriteComp->RegisterComponent();
		SpawnedSprites.Add(SpriteComp);
	}
}
