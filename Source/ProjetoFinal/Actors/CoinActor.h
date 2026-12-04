#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CoinActor.generated.h"

class UPaperFlipbookComponent;
class USceneComponent;
class USoundBase;
class USphereComponent;

/** Collectible floating coin with vertical sine bobbing and overlap guard. */
UCLASS()
class PROJETOFINAL_API ACoinActor : public AActor
{
	GENERATED_BODY()

public:
	ACoinActor();

	virtual void Tick(float DeltaSeconds) override;

	void LaunchPop(const FVector& InitialVelocity, float FloorZ);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Coin")
	bool bCountInStageTotal = true;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION(BlueprintImplementableEvent, Category="Coin")
	void BP_OnCollected(AActor* Collector);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UPaperFlipbookComponent* PaperFlipbook;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	USphereComponent* Sphere;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Coin", meta=(ClampMin="1"))
	int32 Value = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio")
	USoundBase* SomMoeda = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Coin")
	float BobSpeed = 3.2f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Coin")
	float BobAmplitude = 10.0f;

private:
	float TempoBob = 0.0f;
	bool bCollected = false;
	bool bPopping = false;
	FVector PopVelocity = FVector::ZeroVector;
	float PopFloorZ = 0.0f;
	float PickupDelayTimer = 0.0f;
};
