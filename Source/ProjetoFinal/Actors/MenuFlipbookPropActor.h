#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MenuFlipbookPropActor.generated.h"

class UPaperFlipbook;
class UPaperFlipbookComponent;
class USceneComponent;

/** Lightweight animated Paper2D flipbook prop for the 0-menu living diorama (hero, coins, distant bats). */
UCLASS(Blueprintable)
class PROJETOFINAL_API AMenuFlipbookPropActor : public AActor
{
	GENERATED_BODY()

public:
	AMenuFlipbookPropActor();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UPaperFlipbookComponent* FlipbookComp;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MenuDiorama")
	UPaperFlipbook* Flipbook = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MenuDiorama")
	FLinearColor SpriteTint = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MenuDiorama")
	float PlayRate = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MenuDiorama")
	bool bFaceLeft = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MenuDiorama")
	float HoverAmplitude = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MenuDiorama")
	float HoverSpeed = 1.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MenuDiorama")
	float DriftAmplitudeY = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MenuDiorama")
	float DriftSpeedY = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MenuDiorama")
	bool bOrientToDrift = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MenuDiorama")
	float PhaseOffset = 0.0f;

private:
	void ApplyFlipbookVisuals();

	FVector BaseLocation = FVector::ZeroVector;
	float MotionClock = 0.0f;
};
