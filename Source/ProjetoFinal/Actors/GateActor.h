#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GateActor.generated.h"

class UBoxComponent;
class UPaperSpriteComponent;
class UPointLightComponent;
class USceneComponent;
class USoundBase;
class UUserWidget;

/** Stage exit gothic archway + animated portcullis unlocked when all level enemies are defeated. */
UCLASS()
class PROJETOFINAL_API AGateActor : public AActor
{
	GENERATED_BODY()

public:
	AGateActor();

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void HandleBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleGateStateChanged(bool bUnlocked, int32 CoinsHave, int32 CoinsNeeded, int32 EnemiesLeft);

	UFUNCTION(BlueprintImplementableEvent, Category="Portal")
	void BP_OnPortalUnlocked();

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UPaperSpriteComponent* GateArchSprite;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UPaperSpriteComponent* GatePortcullisSprite;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UBoxComponent* Box;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UPointLightComponent* LuzPortal;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Portal")
	FName ProximoNivel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Portal", meta=(ClampMin="0"))
	int32 MoedasNecessarias = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Portal")
	bool bUltimoNivel = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio")
	USoundBase* SomVitoria = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="UI")
	TSubclassOf<UUserWidget> VictoryWidgetClass;

private:
	void UpdatePortalLight(bool bUnlocked);
	void ApplyDoorOpenVisual(float Alpha);

	float DoorBaseScale = 5.6f;
	float PortcullisBaseZ = 92.4f;
	float PortcullisOpenAlpha = 0.0f;
	bool bTriggered = false;
	bool bWasUnlocked = false;
};