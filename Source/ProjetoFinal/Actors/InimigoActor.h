#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InimigoActor.generated.h"

class AEfeitoMorteActor;
class UMaterialInterface;
class UPaperFlipbook;
class UPaperFlipbookComponent;
class USoundBase;
class USphereComponent;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EEnemyArchetype : uint8
{
	Auto,
	Skeleton,
	Bat,
	Hellhound,
	Ogre
};

UENUM()
enum class EEnemyAIState : uint8
{
	Patrol,
	Telegraph,
	Attack,
	Recover
};

/** Patrolling enemy actor with distinct archetypes, ledge detection, telegraphed attacks, hit-stop/squash feedback, and diegetic HP indicator. */
UCLASS()
class PROJETOFINAL_API AInimigoActor : public AActor
{
	GENERATED_BODY()

public:
	AInimigoActor();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void HandleActorBeginOverlap(AActor* OverlappedActor, AActor* OtherActor);

	UFUNCTION(BlueprintImplementableEvent, Category="Enemy")
	void BP_OnHit(int32 RemainingHealth);

	UFUNCTION(BlueprintImplementableEvent, Category="Enemy")
	void BP_OnDefeated();

private:
	void ResolveArchetype();
	void UpdateSpriteFacing();
	void RestoreHitFlashColor();
	bool HasGroundAhead(float MoveDirY) const;
	bool HasWallAhead(float MoveDirY) const;
	void UpdateHealthBar();

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	USphereComponent* Sphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UPaperFlipbookComponent* FlipbookInimigo1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UStaticMeshComponent* HPBarMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy")
	EEnemyArchetype Archetype = EEnemyArchetype::Auto;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy")
	UPaperFlipbook* FlipbookInimigo = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Enemy")
	UPaperFlipbook* FlipbookSkeletonAttack = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy")
	bool bVoando = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy", meta=(ClampMin="0.0"))
	float Velocidade = 180.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy", meta=(ClampMin="0.0"))
	float DistanciaPatrulha = 320.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy", meta=(ClampMin="1"))
	int32 Vida = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy")
	bool bSpriteOlhaEsquerda = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio")
	USoundBase* SomHit = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Audio")
	USoundBase* SomMorte = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Audio")
	USoundBase* SomExplosion = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="FX")
	TSubclassOf<AEfeitoMorteActor> EfeitoMorteClass;

private:
	EEnemyArchetype ResolvedArchetype = EEnemyArchetype::Skeleton;
	EEnemyAIState AIState = EEnemyAIState::Patrol;
	int32 MaxVida = 1;
	float InitialY = 0.0f;
	float InitialZ = 0.0f;
	float Direction = 1.0f;
	float ElapsedTime = 0.0f;
	float StateTimer = 0.0f;
	float AttackCooldownTimer = 0.0f;
	float BaseSpriteScale = 1.0f;
	FVector2D SpriteScaleMult = FVector2D(1.0f, 1.0f);
	FVector DiveTargetLocation = FVector::ZeroVector;
	FVector DiveStartLocation = FVector::ZeroVector;
	bool bHitFlashActive = false;
	bool bDead = false;
	bool bRegisteredWithGameMode = false;
	FTimerHandle HitFlashTimerHandle;
};