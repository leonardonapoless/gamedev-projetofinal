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
	int32 DepthQuantity = 8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sprites")
	float DepthDistance = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sprites")
	UPaperSprite* Sprite = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sprites")
	FLinearColor SpriteTint = FLinearColor::White;

	/** Brightness multiplier applied to the deepest back slice for a shaded 2.5D extrusion look. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sprites", meta=(ClampMin="0.1", ClampMax="1.0"))
	float BackSliceBrightness = 0.65f;

	/** When true, extrudes slices along local -Y (away from the -X camera when actor Yaw=90). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sprites")
	bool bStackBackward = true;

	/** Rebuild all stacked depth sprite slices immediately. */
	UFUNCTION(BlueprintCallable, Category="Sprites")
	void RefreshDepthSprites();

private:
	void RebuildSprites();

	UPROPERTY(Transient)
	TArray<UPaperSpriteComponent*> SpawnedSprites;
};
