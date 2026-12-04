#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SpriteRotationActor.generated.h"

class UPaperSprite;
class UPaperSpriteComponent;
class USceneComponent;

/** Decorative 2.5D radial sprite cluster spawning rotated PaperSpriteComponents around Yaw. */
UCLASS()
class PROJETOFINAL_API ASpriteRotationActor : public AActor
{
	GENERATED_BODY()

public:
	ASpriteRotationActor();

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;

public:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	USceneComponent* SceneRoot;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sprites", meta=(ClampMin="0", ClampMax="64"))
	int32 RotationQuantity = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sprites")
	UPaperSprite* Sprite = nullptr;

private:
	void RebuildSprites();

	UPROPERTY(Transient)
	TArray<UPaperSpriteComponent*> SpawnedSprites;
};
