#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HealthPickupActor.generated.h"

class UPaperSpriteComponent;
class UPointLightComponent;
class USceneComponent;
class USoundBase;
class USphereComponent;

/** Restores +1 HP when collected by an injured player. */
UCLASS(Blueprintable)
class PROJETOFINAL_API AHealthPickupActor : public AActor
{
	GENERATED_BODY()

public:
	AHealthPickupActor();

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	USphereComponent* Sphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UPaperSpriteComponent* PickupSprite;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UPointLightComponent* GlowLight;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Audio")
	USoundBase* SomHeal = nullptr;

private:
	float BobClock = 0.0f;
	bool bCollected = false;
};