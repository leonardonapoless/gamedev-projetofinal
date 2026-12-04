#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "RatinhoCharacter.generated.h"

class AProjetilActor;
class UCameraComponent;
class UPaperFlipbook;
class UPaperFlipbookComponent;
class USoundBase;
class USpringArmComponent;
class UUserWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCoinsChanged, int32, NewCoins);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHealthChangedSignature, int32, CurrentHealth, int32, MaxHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPlayerDied);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPauseStateChanged, bool, bPaused);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnFirstMovement);

/** 2.5D side-scrolling player character with tight platformer physics, health/i-frames, air dash, look-ahead camera, hit-stop, trauma shake, and squash/stretch. */
UCLASS()
class PROJETOFINAL_API ARatinhoCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ARatinhoCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void Landed(const FHitResult& Hit) override;

	UFUNCTION(BlueprintCallable, Category="Player|Inventory")
	void AddCoins(int32 Amount);

	UFUNCTION(BlueprintPure, Category="Player|Inventory")
	int32 GetCoins() const { return Bank; }

	UFUNCTION(BlueprintPure, Category="Player|Health")
	int32 GetCurrentHealth() const { return CurrentHealth; }

	UFUNCTION(BlueprintPure, Category="Player|Health")
	int32 GetMaxHealth() const { return MaxHealth; }

	UFUNCTION(BlueprintPure, Category="Player|State")
	bool IsDead() const { return bMorto; }

	UFUNCTION(BlueprintPure, Category="Player|State")
	bool IsDashing() const { return bDeslizando; }

	UFUNCTION(BlueprintCallable, Category="Player|Health")
	void TakeDamageHit(int32 Damage, const FVector& KnockbackImpulse);

	UFUNCTION(BlueprintCallable, Category="Player|Health")
	bool Heal(int32 Amount);

	UFUNCTION(BlueprintCallable, Category="Player|State")
	void SetCheckpointLocation(const FVector& NewLoc);

	void ResetAirDash() { bCanAirDash = true; }

	UFUNCTION(BlueprintCallable, Category="Player|Feel")
	void AddCameraTrauma(float Amount);

	UFUNCTION(BlueprintCallable, Category="Player|Feel")
	void TriggerHitStop(float DurationSeconds, float TimeDilation = 0.06f);

	void TriggerSpriteSquash(float ScaleHoriz, float ScaleVert);

	UFUNCTION(BlueprintCallable, Category="Player|State")
	void Morrer();

	UFUNCTION(BlueprintCallable, Category="Player|UI")
	void TogglePause();

	UFUNCTION(BlueprintCallable, Category="Player|UI")
	void ResumeFromPause();

	UPROPERTY(BlueprintAssignable, Category="Events")
	FOnCoinsChanged OnCoinsChanged;

	UPROPERTY(BlueprintAssignable, Category="Events")
	FOnHealthChangedSignature OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category="Events")
	FOnPlayerDied OnPlayerDied;

	UPROPERTY(BlueprintAssignable, Category="Events")
	FOnPauseStateChanged OnPauseStateChanged;

	UPROPERTY(BlueprintAssignable, Category="Events")
	FOnFirstMovement OnFirstMovement;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void MoveHorizontal(float Value);
	void UpdateAimUpAxis(float Value);
	void HandleJumpPressed();
	void HandleJumpReleased();
	void HandleSlidePressed();
	void HandleAttackPressed();
	void HandleShootHorizontal();
	void HandleShootUp();

	void ExecuteShoot(const FVector& SpawnOffset, const FRotator& SpawnRotation);
	void UpdateAnimation();
	void FinishSlide();
	void ResetSlideCooldown();
	void FinishAttack();
	void ResetShootCooldown();
	void EndInvulnerability();
	void ShowGameOverScreen();
	void UpdateCameraAndFeel(float DeltaSeconds);
	void PlayFootstepSFX();

	UFUNCTION(BlueprintImplementableEvent, Category="Player|Hooks")
	void BP_OnCoinCollected(int32 NewTotal);

	UFUNCTION(BlueprintImplementableEvent, Category="Player|Hooks")
	void BP_OnJump();

	UFUNCTION(BlueprintImplementableEvent, Category="Player|Hooks")
	void BP_OnSlide();

	UFUNCTION(BlueprintImplementableEvent, Category="Player|Hooks")
	void BP_OnShoot();

	UFUNCTION(BlueprintImplementableEvent, Category="Player|Hooks")
	void BP_OnDied();

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UPaperFlipbookComponent* PaperFlipbook;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	USpringArmComponent* SpringArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UCameraComponent* Camera;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Animation")
	UPaperFlipbook* FlipbookIdle = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Animation")
	UPaperFlipbook* FlipbookRun = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Animation")
	UPaperFlipbook* FlipbookJump = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Animation")
	UPaperFlipbook* FlipbookFall = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Animation")
	UPaperFlipbook* FlipbookSlide = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Animation")
	UPaperFlipbook* FlipbookAttack = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Animation")
	UPaperFlipbook* FlipbookSomersault = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Animation")
	UPaperFlipbook* FlipbookDie = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Audio")
	USoundBase* SomPulo = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Audio")
	USoundBase* SomSlide = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Audio")
	USoundBase* SomTiro = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Audio")
	USoundBase* SomMorte = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Audio")
	USoundBase* SomHit = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Audio")
	USoundBase* SomLanding = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Audio")
	USoundBase* SomStepGrass = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Audio")
	USoundBase* SomStepRock = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Audio")
	USoundBase* SomStepWood = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Combat")
	TSubclassOf<AProjetilActor> ProjetilClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="UI")
	TSubclassOf<UUserWidget> HUDWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="UI")
	TSubclassOf<UUserWidget> PauseWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="UI")
	TSubclassOf<UUserWidget> GameOverWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Health", meta=(ClampMin="1", ClampMax="10"))
	int32 MaxHealth = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bounds")
	float LevelMinY = -2220.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bounds")
	float LevelMaxY = 3420.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bounds")
	float CameraEdgeMarginY = 560.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Movement", meta=(ClampMin="0.0", ClampMax="0.3"))
	float CoyoteTimeSeconds = 0.12f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Movement", meta=(ClampMin="0.0", ClampMax="0.3"))
	float JumpBufferSeconds = 0.13f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Movement")
	float KillPlaneZ = -480.0f;

protected:
	UPROPERTY(BlueprintReadOnly, Category="Player|State")
	int32 Bank = 0;

	UPROPERTY(BlueprintReadOnly, Category="Player|State")
	int32 CurrentHealth = 1;

	UPROPERTY(BlueprintReadOnly, Category="Player|State")
	bool bOlhandoDireita = true;

	UPROPERTY(BlueprintReadOnly, Category="Player|State")
	bool bMorto = false;

	UPROPERTY(BlueprintReadOnly, Category="Player|State")
	bool bAtacando = false;

	UPROPERTY(BlueprintReadOnly, Category="Player|State")
	bool bDeslizando = false;

	UPROPERTY(BlueprintReadOnly, Category="Player|State")
	bool bPodeAtirar = true;

	UPROPERTY(BlueprintReadOnly, Category="Player|State")
	bool bPodeDeslizar = true;

	UPROPERTY(Transient, BlueprintReadOnly, Category="UI")
	UUserWidget* HUDWidget = nullptr;

	UPROPERTY(Transient, BlueprintReadOnly, Category="UI")
	UUserWidget* PauseWidget = nullptr;

private:
	float LastGroundedTime = -10.0f;
	float LastJumpPressTime = -10.0f;
	float AimUpValue = 0.0f;
	float CameraTrauma = 0.0f;
	float ShakeClock = 0.0f;
	double HitStopEndRealTime = 0.0;
	int32 HitStopToken = 0;
	bool bHitStopActive = false;
	bool bJumpHeld = false;
	bool bHasMovedOnce = false;
	bool bCanAirDash = true;
	bool bInvulnerable = false;
	bool bDashInvulnerable = false;
	float FootstepTimer = 0.0f;
	FVector2D SpriteScaleMult = FVector2D(1.0f, 1.0f);
	FVector SafeRespawnLocation = FVector(1740.0f, -2100.0f, 90.0f);

	FTimerHandle SlideEndTimerHandle;
	FTimerHandle SlideCooldownTimerHandle;
	FTimerHandle AttackEndTimerHandle;
	FTimerHandle ShootCooldownTimerHandle;
	FTimerHandle InvulnerabilityTimerHandle;
	FTimerHandle GameOverTimerHandle;
};