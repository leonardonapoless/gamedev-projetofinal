#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MovingPlatformActor.generated.h"

class UMaterialInterface;
class USceneComponent;
class UStaticMeshComponent;

/** Smoothly cosine-eased moving platform supporting horizontal or vertical traversal. */
UCLASS(Blueprintable)
class PROJETOFINAL_API AMovingPlatformActor : public AActor
{
	GENERATED_BODY()

public:
	AMovingPlatformActor();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UStaticMeshComponent* PlatformMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Platform")
	FVector MoveOffset = FVector(0.0f, 360.0f, 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Platform", meta=(ClampMin="0.1"))
	float MoveSpeed = 1.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Platform")
	float PhaseOffset = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Platform")
	FVector PlatformScale = FVector(2.6f, 2.8f, 0.45f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Platform")
	UMaterialInterface* PlatformMaterial = nullptr;

private:
	FVector StartLocation = FVector::ZeroVector;
	float ElapsedTime = 0.0f;
};