#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ProjetilActor.generated.h"

class UPaperFlipbookComponent;
class UPointLightComponent;
class UProjectileMovementComponent;
class USphereComponent;

/** Player projectile actor with warm dynamic light and static-geometry impact cleanup. */
UCLASS()
class PROJETOFINAL_API AProjetilActor : public AActor
{
	GENERATED_BODY()

public:
	AProjetilActor();

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	USphereComponent* Sphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UPaperFlipbookComponent* PaperFlipbook;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UPointLightComponent* GlowLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UProjectileMovementComponent* ProjectileMovement;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Combat", meta=(ClampMin="1"))
	int32 Damage = 1;
};