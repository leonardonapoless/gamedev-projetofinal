#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SpriteDepthActor.generated.h"

class UPaperSprite;
class UPaperSpriteComponent;
class USceneComponent;

/** Decorative 2.5D background stacker spawning layered PaperSpriteComponents along Y. */
UCLASS()
class PROJETOFINAL_API ASpriteDepthActor : public AActor
{
	GENERATED_BODY()

public:
	ASpriteDepthActor();

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;

public:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	USceneComponent* SceneRoot;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sprites", meta=(ClampMin="0", ClampMax="200"))
	int32 DepthQuantity = 6;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sprites")
	float DepthDistance = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sprites")
	UPaperSprite* Sprite = nullptr;

private:
	void RebuildSprites();

	UPROPERTY(Transient)
	TArray<UPaperSpriteComponent*> SpawnedSprites;
};
