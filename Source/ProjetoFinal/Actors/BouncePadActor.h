#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BouncePadActor.generated.h"

class UBoxComponent;
class UPaperSpriteComponent;
class UPointLightComponent;
class USceneComponent;
class USoundBase;

/** High-verticality spring pad launching the player upward, refreshing double jump & air dash. */
UCLASS(Blueprintable)
class PROJETOFINAL_API ABouncePadActor : public AActor
{
	GENERATED_BODY()

public:
	ABouncePadActor();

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
	UPaperSpriteComponent* PadSprite;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UPointLightComponent* GlowLight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bounce", meta=(ClampMin="400.0"))
	float LaunchVelocityZ = 1360.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Audio")
	USoundBase* SomBounce = nullptr;

private:
	float SquashAnim = 1.0f;
	float CooldownTimer = 0.0f;
};