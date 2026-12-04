#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MusicaFaseActor.generated.h"

class UAudioComponent;
class USceneComponent;
class USoundBase;

/** Stage background music player actor configured per level instance. */
UCLASS()
class PROJETOFINAL_API AMusicaFaseActor : public AActor
{
	GENERATED_BODY()

public:
	AMusicaFaseActor();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	USceneComponent* Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UAudioComponent* MusicaFundo1;

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio")
	USoundBase* TrilhaSonora = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio", meta=(ClampMin="0.0", ClampMax="2.0"))
	float Volume = 0.6f;
};
