#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HazardActor.generated.h"

class UBoxComponent;
class UPaperSpriteComponent;
class USceneComponent;

/** Spike / skull hazard dealing 1 HP knockback damage instead of unfair instant death. */
UCLASS(Blueprintable)
class PROJETOFINAL_API AHazardActor : public AActor
{
	GENERATED_BODY()

public:
	AHazardActor();

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UBoxComponent* DamageBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UPaperSpriteComponent* HazardSprite;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hazard", meta=(ClampMin="1"))
	int32 Damage = 1;
};