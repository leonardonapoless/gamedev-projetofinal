#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FloatingDreamPropActor.generated.h"

class UPaperSprite;
class UPaperSpriteComponent;
class USceneComponent;

/** Decorative surreal dreamcore background prop with gentle sinusoidal vertical drift and zero collision. */
UCLASS(Blueprintable)
class PROJETOFINAL_API AFloatingDreamPropActor : public AActor
{
	GENERATED_BODY()

public:
	AFloatingDreamPropActor();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UPaperSpriteComponent* SpriteComp;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dreamcore")
	UPaperSprite* Sprite = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dreamcore")
	FLinearColor SpriteTint = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dreamcore")
	float HoverAmplitude = 18.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dreamcore")
	float HoverSpeed = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dreamcore")
	float PhaseOffset = 0.0f;

private:
	float BaseZ = 0.0f;
	float HoverClock = 0.0f;
};
