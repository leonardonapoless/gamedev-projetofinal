#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MenuDioramaControllerActor.generated.h"

class ACameraActor;
class AStaticMeshActor;
class UPointLightComponent;
class USceneComponent;

/** Drives subtle parallax camera breathing, warm firelight/lantern flicker, and drifting twilight fireflies in 0-menu. */
UCLASS(Blueprintable)
class PROJETOFINAL_API AMenuDioramaControllerActor : public AActor
{
	GENERATED_BODY()

public:
	AMenuDioramaControllerActor();

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	USceneComponent* SceneRoot;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera")
	float CameraDriftAmplitudeY = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera")
	float CameraDriftAmplitudeZ = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera")
	float CameraDriftSpeed = 0.28f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera")
	float CameraSwayDegrees = 0.24f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Atmosphere")
	float BrazierFlickerRatio = 0.14f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Atmosphere")
	float LampFlickerRatio = 0.06f;

private:
	struct FFlickerLightEntry
	{
		TWeakObjectPtr<UPointLightComponent> LightComp;
		float BaseIntensity = 0.0f;
		float FlickerRatio = 0.08f;
		float Phase = 0.0f;
	};

	struct FFireflyEntry
	{
		TWeakObjectPtr<AStaticMeshActor> Actor;
		FVector BaseLocation = FVector::ZeroVector;
		FVector BaseScale = FVector::OneVector;
		float Phase = 0.0f;
		float Speed = 0.8f;
		float AmpY = 24.0f;
		float AmpZ = 14.0f;
	};

	TWeakObjectPtr<ACameraActor> MenuCamera;
	FVector BaseCameraLocation = FVector::ZeroVector;
	FRotator BaseCameraRotation = FRotator::ZeroRotator;

	TArray<FFlickerLightEntry> FlickerLights;
	TArray<FFireflyEntry> Fireflies;
	float ElapsedClock = 0.0f;
};
