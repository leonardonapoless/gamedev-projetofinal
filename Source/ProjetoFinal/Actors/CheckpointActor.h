#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CheckpointActor.generated.h"

class UBoxComponent;
class UPaperSpriteComponent;
class UPointLightComponent;
class USceneComponent;
class USoundBase;

/** Igniting brazier checkpoint saving safe respawn point and healing +1 HP on first pass. */
UCLASS(Blueprintable)
class PROJETOFINAL_API ACheckpointActor : public AActor
{
	GENERATED_BODY()

public:
	ACheckpointActor();

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleTriggerOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UBoxComponent* TriggerBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UPaperSpriteComponent* BrazierSprite;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UPointLightComponent* FlameLight;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Audio")
	USoundBase* SomIgnite = nullptr;

private:
	bool bActivated = false;
	float FlickerClock = 0.0f;
};