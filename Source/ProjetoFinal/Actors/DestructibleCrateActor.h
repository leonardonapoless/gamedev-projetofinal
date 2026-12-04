#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DestructibleCrateActor.generated.h"

class UBoxComponent;
class UPaperSpriteComponent;
class UPointLightComponent;
class USceneComponent;
class USoundBase;

/** Treasure chest opened on touch, dash, or projectile hit: plays squash-pop animation, stays visibly opened, and ejects arcing coins. */
UCLASS(Blueprintable)
class PROJETOFINAL_API ADestructibleCrateActor : public AActor
{
	GENERATED_BODY()

public:
	ADestructibleCrateActor();
	static constexpr float DefaultWorldHeightCm = 34.0f;

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleHitOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UBoxComponent* HitBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UPaperSpriteComponent* CrateSprite;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UPointLightComponent* ChestGlow;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crate", meta=(ClampMin="0", ClampMax="10"))
	int32 CoinDropCount = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crate")
	bool bDropsHeart = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Audio")
	USoundBase* SomBreak = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Audio")
	USoundBase* SomOpen = nullptr;

private:
	bool bBroken = false;
	float OpenAnimTimer = 0.0f;
};
